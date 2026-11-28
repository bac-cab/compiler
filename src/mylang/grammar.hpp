#pragma once

#include <memory>

#include "ast.hpp"
#include "lexicon.hpp"
#include "mylang/error.hpp"
#include "mylang/types.hpp"
#include "parsing/grammar.hpp"
#include "parsing/parser.hpp"

template <>
inline auto parsing::grammar::FromToken<mylang::Integer>(Token token) {
    return std::stoi(std::move(token.lexeme));
}

template <>
inline auto parsing::grammar::FromToken<mylang::Identifier>(Token token) {
    return std::move(token.lexeme);
}

template <>
inline auto parsing::grammar::FromToken<mylang::Type>(Token token) {
    return mylang::types::FromString(token.lexeme);
}

namespace mylang {

using namespace ast;
using namespace parsing;
using namespace parsing::grammar;

// This grammar is a bit bloated because it has to be LL1
using TopLevel = Nonterminal<"top", None>;
using TopLevelStatement = Nonterminal<"top_stmt", Ptr<FunNode>>;
using Block = Nonterminal<"block", Ptr<BlockNode>>;
using Statement = Nonterminal<"stmt", Ptr<StatementNode>>;
using VarDeclaration = Nonterminal<"decl", Ptr<AssignmentNode>>;
using ExpressionList = Nonterminal<"expr_list", Ptr<ExpressionListNode>>;
using ExpressionList_ = Nonterminal<"expr_list'", Ptr<ExpressionListNode>>;
using Expression = Nonterminal<"expr", Ptr<ExpressionNode>>;
using Expression_ = Nonterminal<"expr'", Ptr<BinaryOperationNode>>;
using Term = Nonterminal<"term", Ptr<ExpressionNode>>;
using Term_ = Nonterminal<"term'", Ptr<BinaryOperationNode>>;
using Factor = Nonterminal<"fact", Ptr<ExpressionNode>>;
using ElemExpression = Nonterminal<"elem", Ptr<ExpressionNode>>;
using MaybeCall = Nonterminal<"mb_call", Ptr<CallNode>>;
using Comparison = Nonterminal<"comp", Ptr<ExpressionNode>>;
using ArgList = Nonterminal<"args", std::list<std::string>>;
using ArgList_ = Nonterminal<"args'", std::list<std::string>>;
using FunctionDefinition = Nonterminal<"fun", Ptr<FunNode>>;
using ReturnStatement = Nonterminal<"ret", Ptr<ExpressionNode>>;
using Evaluation = Nonterminal<"eval", Ptr<StatementNode>>;
using SaveLocation = Nonterminal<"save", Ptr<IdNode>>;
using IfElseStatement = Nonterminal<"ifelse", Ptr<IfElseNode>>;
using ElseStatement = Nonterminal<"else", Ptr<BlockNode>>;
using Arithmetic1 = Nonterminal<"arithm1", char>;
using Arithmetic2 = Nonterminal<"arithm2", char>;

using Nonterminals = typelist::Typelist<
    TopLevelStatement, TopLevel, Block, Statement, ReturnStatement, Evaluation,
    SaveLocation, VarDeclaration, Expression, Expression_, ExpressionList,
    ExpressionList_, Term, Term_, Factor, ElemExpression, MaybeCall,
    FunctionDefinition, ArgList, ArgList_, IfElseStatement, ElseStatement,
    Arithmetic1, Arithmetic2>;
using Terminals = MyLexicon::List;

// clang-format off
using Productions = typelist::Typelist<
    TopLevel::Produce<TopLevelStatement, TopLevel>,
    TopLevelStatement::Produce<Expression, Semicolon>::AndThen<[](auto expr, auto) {
            return std::make_shared<FunNode>(
                            "",
                            std::list<std::string>{},
                            std::make_shared<BlockNode>(expr),
                            types::MyType::kUndefined);
        }>,
    TopLevelStatement::Produce<FunctionDefinition>,
    Block::Produce<Statement, Block>::AndThen<[](auto stmt, auto block) {
            block->stmts.push_front(stmt);
            return block;
        }>,
    Block::Produce<ReturnStatement>::AndThen<[](auto ret) {
            return std::make_shared<BlockNode>(ret);
        }>,
    Block::Produce<>::AndThen<[]() -> Ptr<BlockNode> { return std::make_shared<BlockNode>(); }>,
    IfElseStatement::Produce<If, Expression, CurlyOpen, Block, CurlyClose, ElseStatement>::AndThen<
            [](auto, auto cond, auto, auto then_block, auto,  auto else_block) {
                return std::make_shared<IfElseNode>(cond, then_block, else_block);
            }>,
    ElseStatement::Produce<Else, CurlyOpen, Block, CurlyClose>,
    ElseStatement::Produce<>::AndThen<[]() -> Ptr<BlockNode> { return std::make_shared<BlockNode>(); }>,
    Statement::Produce<VarDeclaration, Semicolon>,
    Statement::Produce<Evaluation, Semicolon>::AndThen<[](auto expr, auto) {
            return std::move(expr);
        }>,
    Statement::Produce<IfElseStatement>,
    ReturnStatement::Produce<Ret, Expression, Semicolon>,
    FunctionDefinition::Produce<
            Function, Identifier, BracketOpen, ArgList, BracketClose, 
            RightArrow, Type, CurlyOpen, Block, CurlyClose>::AndThen<
                [](auto, auto id, auto, auto args, auto, 
                   auto, auto tp, auto, auto stmts, auto) {
            return std::make_shared<FunNode>(std::move(id), std::move(args), std::move(stmts), std::move(tp));
        }>,
    ArgList::Produce<Identifier, ArgList_>::AndThen<[](auto id, auto others) {
            others.push_front(std::move(id));
            return std::move(others);
        }>,
    ArgList::Produce<>::AndThen<[]() -> std::list<std::string> {return {};}>,
    ArgList_::Produce<Comma, ArgList>,
    ArgList_::Produce<>::AndThen<[]() -> std::list<std::string> {return {};}>,
    VarDeclaration::Produce<Let, Identifier, Assign, Expression>::AndThen<[](auto, std::string id, auto, auto expr) {
            return std::make_shared<AssignmentNode>(id, expr, true);
        }>,
    Evaluation::Produce<Expression, SaveLocation>::AndThen<[](auto expr, auto save) -> Ptr<StatementNode> {
            if (save) {
                return std::make_shared<AssignmentNode>(save->id, expr, false);
            }
            return expr;
        }>,
    SaveLocation::Produce<RightArrow, Identifier>::AndThen<
            [](auto, auto id) { return std::make_shared<IdNode>(std::move(id)); }>,
    SaveLocation::Produce<>::AndThen<[]() { return nullptr; }>,
    ExpressionList::Produce<Expression, ExpressionList_>::AndThen<[](auto expr, auto expr_list) {
            return std::make_shared<ExpressionListNode>(std::move(expr), std::move(expr_list));
        }>,
    ExpressionList::Produce<>::AndThen<[]() -> Ptr<ExpressionListNode> { return nullptr; }>,
    ExpressionList_::Produce<Comma, ExpressionList>,
    ExpressionList_::Produce<>::AndThen<[]() -> Ptr<ExpressionListNode> { return nullptr; }>,
    Expression::Produce<Term, Expression_>::AndThen<[](auto term, auto expr) -> Ptr<ExpressionNode> {
            if (expr) {
                expr->lhs = term;
                return expr;
            }
            return term;
        }>,
    Expression_::Produce<Arithmetic2, Expression>::AndThen<[](auto oper, auto expr) {
            return std::make_shared<BinaryOperationNode>(oper, nullptr, std::move(expr));
        }>,
    Expression_::Produce<>::AndThen<[]() -> Ptr<BinaryOperationNode> { return nullptr; }>,
    Term::Produce<Factor, Term_>::AndThen<[](auto fact, auto term) -> Ptr<ExpressionNode> {
            if (term) {
                term->lhs = fact;
                return term;
            }
            return fact;
        }>,
    Term_::Produce<Arithmetic1, Term>::AndThen<[](auto oper, auto term) {
            return std::make_shared<BinaryOperationNode>(oper, nullptr, std::move(term));
        }>,
    Term_::Produce<>::AndThen<[]() -> Ptr<BinaryOperationNode> { return nullptr; }>,
    Factor::Produce<ElemExpression>,
    Factor::Produce<BracketOpen, Expression, BracketClose>,
    Arithmetic1::Produce<Mult>::AndThen<[](auto){ return '*'; }>,
    Arithmetic1::Produce<Div>::AndThen<[](auto){ return '/'; }>,
    Arithmetic2::Produce<Plus>::AndThen<[](auto){ return '+'; }>,
    Arithmetic2::Produce<Minus>::AndThen<[](auto){ return '-'; }>,
    ElemExpression::Produce<Integer>::AndThen<[](int value) { return std::make_shared<ConstantNode>(value); }>,
    ElemExpression::Produce<Identifier, MaybeCall>::AndThen<[](std::string id, auto call) -> Ptr<ExpressionNode> {
            if (call) {
                call->fun_name = std::move(id);
                return std::move(call);
            }
            return std::make_shared<IdNode>(std::move(id));
        }>,
    MaybeCall::Produce<BracketOpen, ExpressionList, BracketClose>::AndThen<[](auto, auto expr_list, auto) {
            return std::make_shared<CallNode>(std::move(expr_list));
        }>,
    MaybeCall::Produce<>::AndThen<[]() -> Ptr<CallNode> { return nullptr; }>>;
// clang-format on

using MyGrammar =
    Grammar<Nonterminals, Terminals, Productions, TopLevelStatement>;

using MyParser = parser::Parser<MyGrammar>;

}  // namespace mylang
