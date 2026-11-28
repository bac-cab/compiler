#pragma once

#include <list>
#include <memory>
#include <string>
#include <variant>

#include "mylang/types.hpp"

namespace mylang {

namespace ast {

template <typename T>
using Ptr = std::shared_ptr<T>;

struct INode;
struct StatementNode;
struct ExpressionNode;

struct BlockNode;
struct ExpressionListNode;
struct BinaryOperationNode;
struct AssignmentNode;
struct ConstantNode;
struct IdNode;
struct CallNode;
struct FunNode;
struct IfElseNode;

using NodeVariant = std::variant<BlockNode, ExpressionListNode, AssignmentNode,
                                 BinaryOperationNode, CallNode, IdNode,
                                 ConstantNode, FunNode, IfElseNode>;

struct INode {
    virtual NodeVariant GetVariant() = 0;
    virtual ~INode() {}
};
struct StatementNode : INode {};
struct BlockNode : INode {
    BlockNode() = default;
    BlockNode(Ptr<ExpressionNode> ret) : ret(std::move(ret)) {}
    BlockNode(auto stmts, auto ret)
        : stmts(std::move(stmts)), ret(std::move(ret)) {}

    NodeVariant GetVariant() final;

    std::list<Ptr<StatementNode>> stmts{};
    Ptr<ExpressionNode> ret{nullptr};
};
struct ExpressionNode : StatementNode {};
struct ExpressionListNode : INode {
    ExpressionListNode(auto first, auto next)
        : first(std::move(first)), next(std::move(next)) {}

    virtual NodeVariant GetVariant() final;

    Ptr<ExpressionNode> first;
    Ptr<ExpressionListNode> next;
};
struct BinaryOperationNode : ExpressionNode {
    BinaryOperationNode(auto oper, auto lhs, auto rhs)
        : oper(oper), lhs(std::move(lhs)), rhs(std::move(rhs)) {}

    NodeVariant GetVariant() final;

    char oper;
    Ptr<ExpressionNode> lhs;
    Ptr<ExpressionNode> rhs;
};
struct AssignmentNode : StatementNode {
    AssignmentNode(auto id, auto val, bool is_decl)
        : id(std::move(id)), val(std::move(val)), is_decl(is_decl) {}

    NodeVariant GetVariant() final;

    std::string id;
    Ptr<ExpressionNode> val;
    bool is_decl;
};
struct IdNode : ExpressionNode {
    IdNode(std::string id) : id(std::move(id)) {}

    NodeVariant GetVariant() final;

    std::string id;
};
struct ConstantNode : ExpressionNode {
    ConstantNode(int value) : value(value) {}

    NodeVariant GetVariant() final;

    int value;
};
struct CallNode : ExpressionNode {
    CallNode(Ptr<ExpressionListNode> args) : args(std::move(args)) {}

    NodeVariant GetVariant() final;

    std::string fun_name{};
    Ptr<ExpressionListNode> args;
};
struct FunNode : INode {
    FunNode(auto fun_name, auto args, auto body, auto ret_type)
        : fun_name(std::move(fun_name)),
          arg_names(std::move(args)),
          body(std::move(body)),
          type{ret_type, std::vector(arg_names.size(), types::MyType::kInt)} {}

    NodeVariant GetVariant() final;

    bool IsAnonymous() const { return fun_name.empty(); }

    std::string fun_name;
    std::list<std::string> arg_names;
    Ptr<BlockNode> body;
    types::MyFunctionType type;
};
struct IfElseNode : StatementNode {
    IfElseNode(auto cond, auto then_block, auto else_block)
        : cond(std::move(cond)),
          then_block(std::move(then_block)),
          else_block(std::move(else_block)) {}

    NodeVariant GetVariant() final;

    Ptr<ExpressionNode> cond;
    Ptr<BlockNode> then_block;
    Ptr<BlockNode> else_block;
};

}  // namespace ast

}  // namespace mylang
