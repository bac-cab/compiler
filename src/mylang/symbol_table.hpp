#pragma once

#include <llvm/IR/Function.h>
#include <llvm/IR/Instructions.h>

#include <stack>
#include <unordered_map>

#include "mylang/types.hpp"

namespace mylang {

class SymbolTable {
   public:
    using VariableRecord = std::stack<llvm::AllocaInst*>;
    using FunctionRecord = types::MyFunctionType;
    using SymbolName = std::string;
    using Scope = std::stack<VariableRecord*>;

    void AddSymbol(std::string name, llvm::AllocaInst* val);
    llvm::AllocaInst* GetSymbol(std::string name) const;

    void AddFunction(std::string fun, FunctionRecord);
    FunctionRecord GetFunction(std::string fun) const;

    void EnterScope();
    void ExitScope();

   private:
    std::unordered_map<SymbolName, VariableRecord> variables;
    std::unordered_map<SymbolName, FunctionRecord> functions;
    std::stack<Scope> scopes;
};

}  // namespace mylang
