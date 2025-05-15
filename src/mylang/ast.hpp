#pragma once

#include <list>
#include <memory>
#include <string>
#include <variant>

namespace mylang {

namespace ast {

template <typename T>
using Ptr = std::shared_ptr<T>;

struct AbstractNode;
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

using NodeVariant =
    std::variant<BlockNode, ExpressionListNode, AssignmentNode,
                 BinaryOperationNode, CallNode, IdNode, ConstantNode, FunNode>;

struct AbstractNode {
    virtual NodeVariant GetVariant() = 0;
    virtual ~AbstractNode() {}
};
struct StatementNode : AbstractNode {};
struct BlockNode : AbstractNode {
    BlockNode(auto first, auto next)
        : first(std::move(first)), next(std::move(next)) {}

    NodeVariant GetVariant() final;

    Ptr<StatementNode> first;
    Ptr<BlockNode> next;
};
struct ExpressionNode : StatementNode {};
struct ExpressionListNode : AbstractNode {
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
    AssignmentNode(auto lhs, auto rhs)
        : lhs(std::move(lhs)), rhs(std::move(rhs)) {}

    NodeVariant GetVariant() final;

    std::string lhs;
    Ptr<ExpressionNode> rhs;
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
struct FunNode : StatementNode {
    FunNode(auto fun_name, auto arg_names, auto body)
        : fun_name(std::move(fun_name)),
          arg_names(std::move(arg_names)),
          body(std::move(body)) {}

    NodeVariant GetVariant() final;

    bool IsAnonymous() const {
        return fun_name.empty();
    }

    std::string fun_name;
    std::list<std::string> arg_names;
    Ptr<BlockNode> body;
};

}  // namespace ast

}  // namespace mylang
