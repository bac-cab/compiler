#include <format>
#include <fstream>
#include <iostream>

#include "common/error.hpp"
#include "common/location.hpp"
#include "mylang/grammar.hpp"
#include "mylang/lexicon.hpp"
#include "mylang/llvm_codegen.hpp"
#include "mylang/pretty_print.hpp"

using namespace mylang;
using namespace codegen;

int main(int argc, char* argv[]) {
    if (argc > 2) {
        std::cerr << "Invalid arguments\n";
        return -1;
    }
    bool repl = false;
    std::string filename;
    if (argc == 1) {
        repl = true;
    } else {
        filename = argv[1];
    }

    LlvmJitCompiler::Initialize();

    if (repl) {
        MyLexer lexer(std::cin);
        MyParser parser(lexer);
        ReplShell shell(std::cout);
        while (!parser.Done()) {
            try {
                Ptr<FunNode> ast = parser.Parse();
                shell.EvaluateAndPrint(ast);
            } catch (common::CompilationError& err) {
                auto loc = err.Where();
                std::cerr << std::format("Compilation error (at {}:{}):\n{}\n",
                                         loc.line, loc.position, err.What());
                break;
            }
        }
    } else {
        std::ifstream fin(filename);
        MyLexer lexer(fin);
        MyParser parser(lexer);
        IrGenerator gen("llvm_bin/ir.ll");
        while (!parser.Done()) {
            try {
                Ptr<FunNode> ast = parser.Parse();
                gen.Compile(ast);
            } catch (common::CompilationError& err) {
                auto loc = err.Where();
                std::cerr << std::format("Compilation error (at {}:{}):\n{}\n",
                                         loc.line, loc.position, err.What());
                break;
            }
        }
        gen.Spew();
    }
}
