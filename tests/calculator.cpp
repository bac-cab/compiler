#include <gtest/gtest.h>

#include <cstdio>
#include <iostream>

#include "common/location.hpp"
#include "lexing/error.hpp"
#include "lexing/lexer.hpp"
#include "lexing/lexicon.hpp"
#include "lexing/regex.hpp"
#include "parsing/error.hpp"
#include "parsing/grammar.hpp"
#include "parsing/parser.hpp"
#include "util/typelist.hpp"

using namespace lexing;
using namespace lexing::regex;
using namespace parsing;
using namespace parsing::grammar;

using Number = Repeat<FromTo<'0', '9'>>;
using Plus = Char<'+'>;
using Times = Char<'*'>;
using Open = Char<'('>;
using Close = Char<')'>;
using Space = AnyOfLiterals<" ", "\f", "\n", "\r", "\t", "\v">;

template <>
auto grammar::FromToken<Number>(Token token) {
    return std::stoi(token.lexeme);
}

using ArithmLexicon = Lexicon<Number, Plus, Times, Open, Close, Space>;

using Expression = Nonterminal<"expr", int>;
using Expression_ = Nonterminal<"expr'", int>;
using Term = Nonterminal<"term", int>;
using Term_ = Nonterminal<"term'", int>;
using Factor = Nonterminal<"factor", int>;

// The grammar gets a little ugly since it has to be parsed by LL1.
// TODO: eliminate left recursion and such automatically
using Terminals = ArithmLexicon::List;
using Nonterminals =
    typelist::Typelist<Expression, Expression_, Term, Term_, Factor>;
using Productions = typelist::Typelist<
    Expression::Produce<Term, Expression_>::AndThen<[](int x, int y) {
        return x + y;
    }>,
    Expression_::Produce<Plus, Expression>,
    Expression_::Produce<>::AndThen<Constant<0>{}>,
    Term::Produce<Factor, Term_>::AndThen<[](int x, int y) { return x * y; }>,
    Term_::Produce<Times, Term>, Term_::Produce<>::AndThen<Constant<1>{}>,
    Factor::Produce<Number>, Factor::Produce<Open, Expression, Close>>;

using ArithmGrammar = Grammar<Nonterminals, Terminals, Productions, Expression>;

// In order to ignore whitespaces and comments, it makes sense to implement a
// specific lexer that filters the incoming tokens by its own rules.
struct ArithmLexer : public lexer::Lexer<ArithmLexicon> {
    using Parent = lexer::Lexer<ArithmLexicon>;
    static constexpr size_t space_id =
        typelist::find<Space>(ArithmLexicon::List{});
    ArithmLexer(std::basic_istream<char>& stream) : Parent(stream) {}
    Token GetNextToken() override {
        Token token;
        do {
            token = Parent::GetNextToken();
        } while (token.pattern_id == space_id);

        return token;
    }
};

// Test the parser generator part of the project by making a calculator app
class CalculatorTest : public testing::Test {
   protected:
    void SetUp() override {}
    void TearDown() override {}

    int Calculate() { return parser.Parse(); }

    std::stringstream stream;
    ArithmLexer lexer{stream};
    parser::Parser<ArithmGrammar> parser{lexer};
};

TEST_F(CalculatorTest, TwoPlusTwo) {
    stream << "2 + 2";
    int result;
    ASSERT_NO_THROW(result = Calculate());
    EXPECT_EQ(result, 4);
}

TEST_F(CalculatorTest, ManyBrackets) {
    stream << "(((3))) + (4 + (1 * 3) *(3 + (0 + 0)))";
    int result;
    ASSERT_NO_THROW(result = Calculate());
    EXPECT_EQ(result, 16);
}

TEST_F(CalculatorTest, Horner) {
    stream << "7 + 10 * (3 + 10 * (3 + 10 * 1))";
    int result;
    ASSERT_NO_THROW(result = Calculate());
    EXPECT_EQ(result, 1337);
}

TEST_F(CalculatorTest, IncorrectSymbols) {
    stream << "+ai";
    // We should get a syntax error before we get a lexing error
    try {
        Calculate();
    } catch (SyntaxError& e) {
        common::Location expected{1, 1};
        ASSERT_EQ(e.Where(), expected);
    } catch (...) {
        FAIL() << "Unexpected exception";
    }
}

TEST_F(CalculatorTest, IncorrectSymbols2) {
    stream << "1 ai";
    try {
        Calculate();
    } catch (LexingError& e) {
        common::Location expected{1, 3};
        ASSERT_EQ(e.Where(), expected);
    } catch (...) {
        FAIL() << "Unexpected exception";
    }
}

TEST_F(CalculatorTest, IncorrectSyntax) {
    stream << "3 ++";
    try {
        Calculate();
    } catch (SyntaxError& e) {
        common::Location expected{1, 4};
        ASSERT_EQ(e.Where(), expected);
    } catch (...) {
        FAIL() << "Unexpected exception";
    }
}

TEST_F(CalculatorTest, IncorrectSyntax2) {
    stream << "2 + (2 * (2 + 1)";
    EXPECT_THROW(Calculate(), SyntaxError);
}
