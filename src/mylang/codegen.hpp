#pragma once

#include <llvm/IR/IRBuilder.h>
#include <llvm/IR/LLVMContext.h>
#include <llvm/IR/Module.h>

#include "mylang/ast.hpp"
#include "mylang/symbol_table.hpp"
#include "mylang/types.hpp"

namespace mylang {

using BuilderPtr = std::shared_ptr<llvm::IRBuilder<>>;
using ast::Ptr;

class CodeGenerator {
   public:
    CodeGenerator()
        : ctx(std::make_unique<llvm::LLVMContext>()),
          module(std::make_unique<llvm::Module>("global", *ctx)),
          builder(std::make_unique<llvm::IRBuilder<>>(*ctx)) {
        declareStdLib();
    }

    llvm::Value* Generate(Ptr<ast::INode> node);
    llvm::Module& GetModule() { return *module; }

   private:
    void declareStdLib() {
        // TODO: there's better ways to do this
        symbol_table.AddFunction("input", {types::MyType::kInt, {}});
        symbol_table.AddFunction("print",
                                 {types::MyType::kVoid, {types::MyType::kInt}});
    }

    std::unique_ptr<llvm::LLVMContext> ctx{nullptr};
    std::unique_ptr<llvm::Module> module{nullptr};
    std::unique_ptr<llvm::IRBuilder<>> builder{nullptr};
    SymbolTable symbol_table;
};

}  // namespace mylang