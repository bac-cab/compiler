#pragma once

#include <llvm/ExecutionEngine/Orc/Core.h>
#include <llvm/ExecutionEngine/Orc/LLJIT.h>
#include <llvm/IR/DerivedTypes.h>
#include <llvm/IR/Function.h>
#include <llvm/IR/IRBuilder.h>
#include <llvm/IR/LLVMContext.h>
#include <llvm/IR/Module.h>
#include <llvm/IR/Type.h>
#include <llvm/Support/raw_os_ostream.h>

#include <cstdio>
#include <memory>
#include <ostream>

#include "ast.hpp"
#include "mylang/error.hpp"
#include "mylang/symbol_table.hpp"
#include "mylang/types.hpp"

namespace mylang {

namespace codegen {

using namespace ast;
using namespace llvm;

class LlvmJitCompiler {
   protected:
    LlvmJitCompiler()
        : jit(std::move(*orc::LLJITBuilder().create())),
          resource_tracker(jit->getMainJITDylib().createResourceTracker()) {}

    Value* Codegen(Ptr<INode> node);

   public:
    static void Initialize();

   protected:
    void ImportStandardFunctions();

    void NewModule(std::string name);
    void CompileModule(bool anon);

    Function* DeclareFunction(std::string name, FunctionType* ftype);

    AllocaInst* CreateEntryBlockAlloca(Function* fun, StringRef name);

    Type* TypeToLlvm(types::MyType);
    FunctionType* FunctionTypeToLlvm(types::MyFunctionType);

    static constexpr std::string kAnonFunName = "__anon_fun";

    std::unique_ptr<orc::LLJIT> jit;
    std::unique_ptr<LLVMContext> ctx{nullptr};
    std::unique_ptr<Module> module{nullptr};
    std::unique_ptr<IRBuilder<>> builder{nullptr};
    orc::ResourceTrackerSP resource_tracker;
    SymbolTable symbol_table;
    bool separate_modules{true};
};

// Interacts with the user through console
class ReplShell : public LlvmJitCompiler {
   public:
    ReplShell(std::basic_ostream<char>& out) : out(out) {
        separate_modules = true;
    }

    void EvaluateAndPrint(Ptr<FunNode> node);

   private:
    std::basic_ostream<char>& out;
};

// Spews IR to a file to be compiled later with clang
class IrGenerator : public LlvmJitCompiler {
   public:
    IrGenerator(std::string filename)
        : out(filename, err, llvm::sys::fs::OF_Text) {
        separate_modules = false;
        NewModule("global");
        if (err) {
            throw SemanticError("Couldn't open {}:\n{}", filename,
                                err.message());
        }
    }

    void Compile(Ptr<FunNode> node);
    void Spew();

   private:
    std::error_code err;
    raw_fd_ostream out;
};

}  // namespace codegen

}  // namespace mylang
