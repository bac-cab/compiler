#include "symbol_table.hpp"

#include <llvm/ExecutionEngine/JITLink/JITLink.h>

#include <format>

#include "mylang/error.hpp"

namespace mylang {

void SymbolTable::AddSymbol(std::string name, llvm::AllocaInst* val) {
    assert(!scopes.empty());
    VariableRecord& record = variables[name];
    record.push(val);
    Scope& cur_scope = scopes.top();
    cur_scope.push(&record);
}

llvm::AllocaInst* SymbolTable::GetSymbol(std::string name) const {
    if (!variables.contains(name)) {
        return nullptr;
    }
    const auto& record = variables.at(name);
    if (record.empty()) {
        return nullptr;
    }
    return record.top();
}

void SymbolTable::AddFunction(std::string name, FunctionRecord fun) {
    functions[name] = fun;
}

SymbolTable::FunctionRecord SymbolTable::GetFunction(std::string name) const {
    if (!functions.contains(name)) {
        throw SemanticError("Undefined function {}", name);
    }

    return functions.at(name);
}

void SymbolTable::EnterScope() { scopes.emplace(); }

void SymbolTable::ExitScope() {
    assert(!scopes.empty());

    Scope& cur_scope = scopes.top();
    while (!cur_scope.empty()) {
        VariableRecord* record = cur_scope.top();
        assert(record != nullptr);
        record->pop();    // remove this symbol from the global symbol table
        cur_scope.pop();  // remove it from the scope too
    }
}

}  // namespace mylang
