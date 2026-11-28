#include "pretty_print.hpp"

#include <cassert>
#include <format>
#include <iostream>

#include "ast.hpp"
#include "util/overloads.hpp"

namespace mylang {

namespace ast {

namespace {

constexpr size_t kPipeLength = 8;

std::string Pad(std::string s) {
    return std::format("{:─<{}.{}}", s, kPipeLength, kPipeLength);
}

constexpr const char* TPipe = "┬───────";
constexpr const char* IPipe = "│       ";
constexpr const char* EPipe = "├───────";
constexpr const char* LPipe = "└───────";
constexpr const char* OPipe = "        ";

// fst == the thing to print before the first line
// otr == the thing to print before all the others
void DoPrettyPrint(Ptr<INode> node, std::string fst, std::string otr) {
    const auto visitor = overloads{
        [&fst, &otr](const BlockNode& node) {
            size_t idx = 0;
            for (auto stmt : node.stmts) {
                bool is_first = idx == 0;
                bool is_last = idx == node.stmts.size() - 1;

                if (is_last) {
                    DoPrettyPrint(stmt, fst + LPipe, otr + OPipe);
                } else if (is_first) {
                    DoPrettyPrint(stmt, fst + TPipe, otr + IPipe);
                } else {
                    DoPrettyPrint(stmt, fst + EPipe, otr + IPipe);
                }
            }
        },
        [&fst, &otr](const IfElseNode& node) {
            DoPrettyPrint(node.cond, fst + TPipe, otr + IPipe);
            DoPrettyPrint(node.then_block, fst + TPipe, otr + IPipe);
            DoPrettyPrint(node.else_block, fst + LPipe, otr + OPipe);
        },
        [&fst, &otr](const FunNode& node) {
            if (node.body) {
                std::cerr << fst + Pad(std::format("fun {}", node.fun_name))
                          << "┐\n";
                DoPrettyPrint(node.body, otr + OPipe, otr + OPipe);
            } else {
                std::cerr << fst + Pad(std::format("fun {}", node.fun_name))
                          << "\n";
            }
        },

        [&fst, &otr](const ExpressionListNode& node) {
            if (!node.first) {
                return;
            }
            if (node.next) {
                DoPrettyPrint(node.first, fst + EPipe, otr + IPipe);
                DoPrettyPrint(node.next, otr, otr);
            } else {
                DoPrettyPrint(node.first, fst + LPipe, otr + OPipe);
            }
        },

        [&fst, &otr](const BinaryOperationNode& node) {
            assert(node.lhs && node.rhs);
            DoPrettyPrint(node.lhs, fst + Pad(std::string{node.oper}) + TPipe,
                          otr + OPipe + IPipe);
            DoPrettyPrint(node.rhs, otr + OPipe + LPipe, otr + OPipe + OPipe);
        },

        [&fst, &otr](const AssignmentNode& node) {
            DoPrettyPrint(node.val, fst + Pad(node.id + ":="), otr + OPipe);
        },

        [&fst](const IdNode& node) { std::cerr << fst << node.id << "\n"; },

        [&fst](const ConstantNode& node) {
            std::cerr << fst << node.value << "\n";
        },

        [&fst, &otr](const CallNode& node) {
            if (!node.args) {
                std::cerr << fst << node.fun_name + "()" << "\n";
            } else {
                std::cerr << fst << Pad(node.fun_name + "()") << "┐\n";
                DoPrettyPrint(node.args, otr + OPipe, otr + OPipe);
            }
        }};
    std::visit(visitor, node->GetVariant());
}

}  // namespace

void PrettyPrint(Ptr<INode> node) { DoPrettyPrint(node, "", ""); }

}  // namespace ast

}  // namespace mylang
