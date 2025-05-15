#pragma once

#include <llvm-c/Error.h>
#include <llvm/ADT/APInt.h>
#include <llvm/ExecutionEngine/Orc/Core.h>
#include <llvm/ExecutionEngine/Orc/LLJIT.h>
#include <llvm/IR/BasicBlock.h>
#include <llvm/IR/DerivedTypes.h>
#include <llvm/IR/Function.h>
#include <llvm/IR/IRBuilder.h>
#include <llvm/IR/LLVMContext.h>
#include <llvm/IR/Module.h>
#include <llvm/IR/Type.h>
#include <llvm/IR/Verifier.h>

#include <map>
#include <memory>

#include "ast.hpp"

namespace mylang {

namespace codegen {

using namespace ast;
using namespace llvm;

class LlvmJitCompiler {
   public:
    LlvmJitCompiler()
        : jit(std::move(*orc::LLJITBuilder().create())),
          resource_tracker(jit->getMainJITDylib().createResourceTracker()) {}

    void Compile(Ptr<FunNode> node);

    static void Initialize();

   private:
    Value* Codegen(Ptr<AbstractNode> node);

    void NewModule(std::string name);
    void CompileModule(bool anon);

    Function* DeclareFunction(std::string name, FunctionType* ftype);

    static constexpr std::string kAnonFunName = "__anon_fun";

    std::unique_ptr<orc::LLJIT> jit;
    std::unique_ptr<orc::JITDylib> anon_lib{nullptr};
    orc::ResourceTrackerSP resource_tracker;
    std::unique_ptr<LLVMContext> ctx{nullptr};
    std::unique_ptr<Module> module{nullptr};
    std::unique_ptr<IRBuilder<>> builder{nullptr};
    std::map<std::string, FunctionType*> funs;
    std::map<std::string, Value*> vars;
};

}  // namespace codegen

}  // namespace mylang
