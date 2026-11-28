#pragma once

#include <llvm/IR/Instructions.h>

#include <variant>

#include "ast.hpp"
#include "symbol_table.hpp"
#include "types.hpp"
#include "util/overloads.hpp"

namespace mylang {

namespace types {

using namespace ast;

inline MyType GetType(Ptr<INode> node, const SymbolTable& symbol_table) {
    const auto visitor = overloads{
        [](const BlockNode&) -> MyType { assert(false); },

        [](const FunNode&) -> MyType { assert(false); },

        [](const ExpressionListNode&) -> MyType { assert(false); },

        [](const IfElseNode&) -> MyType { assert(false); },

        [](const BinaryOperationNode&) -> MyType { return MyType::kInt; },

        [](const AssignmentNode&) -> MyType { assert(false); },

        [&symbol_table](const IdNode& node) -> MyType {
            auto* type = symbol_table.GetSymbol(node.id)->getAllocatedType();
            if (type->isIntegerTy(1)) {
                return MyType::kBool;
            }
            if (type->isIntegerTy(32)) {
                return MyType::kInt;
            }
            assert(false);
        },

        [](const ConstantNode&) -> MyType { return MyType::kInt; },

        [&symbol_table](const CallNode& node) -> MyType {
            auto fun_type = symbol_table.GetFunction(node.fun_name);
            return fun_type.return_type;
        }};
    return std::visit(visitor, node->GetVariant());
}

}  // namespace types

}  // namespace mylang
