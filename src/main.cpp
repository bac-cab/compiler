#include <llvm/IR/LegacyPassManager.h>
#include <llvm/IR/Verifier.h>
#include <llvm/MC/TargetRegistry.h>
#include <llvm/Support/FileSystem.h>
#include <llvm/Support/FileUtilities.h>
#include <llvm/Support/Path.h>
#include <llvm/Support/Program.h>
#include <llvm/Support/TargetSelect.h>
#include <llvm/Support/raw_ostream.h>
#include <llvm/Target/TargetMachine.h>
#include <llvm/TargetParser/Host.h>

#include <format>
#include <fstream>
#include <iostream>
#include <memory>
#include <optional>
#include <string>
#include <string_view>

#include "common/error.hpp"
#include "mylang/codegen.hpp"
#include "mylang/grammar.hpp"
#include "mylang/lexicon.hpp"

using namespace mylang;

int main(int argc, char* argv[]) {
    const bool dump_ir = argc > 1 && std::string_view(argv[1]) == "--dump-ir";
    const int first = dump_ir ? 2 : 1;
    if (argc != first + 2 || !*argv[first] || !*argv[first + 1]) {
        std::cerr << "Usage: " << argv[0] << " [--dump-ir] <input.myl> <output>\n";
        return 1;
    }
    const char* input = argv[first];
    std::ifstream fin(input);
    if (!fin) {
        std::cerr << "Cannot open input: " << input << '\n';
        return 1;
    }
    llvm::SmallString<128> output(argv[first + 1]);
    if (auto ec = llvm::sys::fs::make_absolute(output)) {
        std::cerr << "Invalid output path: " << ec.message() << '\n';
        return 1;
    }
    if (llvm::sys::fs::equivalent(input, output)) {
        std::cerr << "Input and output must be different files\n";
        return 1;
    }

    MyLexer lexer(fin);
    MyParser parser(lexer);
    CodeGenerator gen;
    while (!parser.Done()) {
        try {
            gen.Generate(parser.Parse());
        } catch (common::CompilationError& err) {
            auto loc = err.Where();
            std::cerr << std::format("Compilation error (at {}:{}):\n{}\n",
                                     loc.line, loc.position, err.What());
            return 1;
        }
    }

    if (llvm::InitializeNativeTarget() || llvm::InitializeNativeTargetAsmPrinter()) {
        std::cerr << "Could not initialize the native LLVM target\n";
        return 1;
    }
    const llvm::Triple triple(llvm::sys::getDefaultTargetTriple());
    std::string error;
    const auto* target = llvm::TargetRegistry::lookupTarget(triple, error);
    if (!target) {
        std::cerr << error << '\n';
        return 1;
    }
    std::unique_ptr<llvm::TargetMachine> machine(target->createTargetMachine(
        triple, "generic", "", llvm::TargetOptions{}, llvm::Reloc::PIC_));
    if (!machine) {
        std::cerr << "Could not create the native LLVM target machine\n";
        return 1;
    }
    auto& module = gen.GetModule();
    module.setTargetTriple(triple);
    module.setDataLayout(machine->createDataLayout());
    if (dump_ir) {
        module.print(llvm::outs(), nullptr);
        llvm::outs().flush();
    }
    if (llvm::verifyModule(module, &llvm::errs())) {
        return 1;
    }

    auto clang = llvm::sys::findProgramByName("clang");
    if (!clang) {
        std::cerr << "Cannot find clang on PATH to link the executable\n";
        return 1;
    }
    int fd;
    llvm::SmallString<128> object;
    if (auto ec = llvm::sys::fs::createTemporaryFile("mylang", "o", fd, object)) {
        std::cerr << "Cannot create temporary object: " << ec.message() << '\n';
        return 1;
    }
    llvm::FileRemover cleanup(object);
    llvm::raw_fd_ostream obj(fd, true);
    llvm::legacy::PassManager passes;
    if (machine->addPassesToEmitFile(passes, obj, nullptr,
                                    llvm::CodeGenFileType::ObjectFile)) {
        std::cerr << "Native target cannot emit an object file\n";
        return 1;
    }
    passes.run(module);
    obj.close();
    if (obj.has_error()) {
        std::cerr << "Cannot write temporary object: " << obj.error().message() << '\n';
        obj.clear_error();
        return 1;
    }

    // Don't let a failed link remove an existing output executable.
    llvm::SmallString<128> staged;
    if (auto ec = llvm::sys::fs::createUniqueFile(
            llvm::sys::path::parent_path(output) + "/.mylang-%%%%%%", staged)) {
        std::cerr << "Cannot create output: " << ec.message() << '\n';
        return 1;
    }
    llvm::FileRemover staged_cleanup(staged);
    const llvm::StringRef args[] = {*clang, object, MYLANG_STDLIB_PATH, "-o",
                                    staged};
    if (llvm::sys::ExecuteAndWait(*clang, args, std::nullopt, {}, 0, 0, &error)) {
        if (!error.empty()) {
            std::cerr << error << '\n';
        }
        return 1;
    }
    if (auto ec = llvm::sys::fs::rename(staged, output)) {
        std::cerr << "Cannot write output: " << ec.message() << '\n';
        return 1;
    }
    staged_cleanup.releaseFile();
    return 0;
}
