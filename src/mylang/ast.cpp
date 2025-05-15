#include "ast.hpp"

#include <cassert>
#include <format>
#include <iostream>

namespace mylang {

namespace ast {

// yep..

NodeVariant BlockNode::GetVariant() {
    return NodeVariant{*this};
}
NodeVariant ExpressionListNode::GetVariant() {
    return NodeVariant{*this};
}
NodeVariant BinaryOperationNode::GetVariant() {
    return NodeVariant{*this};
}
NodeVariant AssignmentNode::GetVariant() {
    return NodeVariant{*this};
}
NodeVariant ConstantNode::GetVariant() {
    return NodeVariant{*this};
}
NodeVariant IdNode::GetVariant() {
    return NodeVariant{*this};
}
NodeVariant CallNode::GetVariant() {
    return NodeVariant{*this};
}
NodeVariant FunNode::GetVariant() {
    return NodeVariant{*this};
}

}  // namespace ast

}  // namespace mylang
