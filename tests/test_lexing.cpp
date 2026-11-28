#include <gtest/gtest.h>

#include <sstream>

#include "lexing/error.hpp"
#include "lexing/lexer.hpp"
#include "lexing/lexicon.hpp"
#include "lexing/regex.hpp"
#include "lexing/token.hpp"

namespace testing {

namespace {

using namespace lexing::regex;
using namespace lexing::token;
using namespace lexing::lexer;

using Letter = AnyOf<FromTo<'a', 'z'>, FromTo<'A', 'Z'>>;
using Digit = FromTo<'0', '9'>;
using Alpha = AnyOf<Letter, Digit>;
using Identifier = Concat<Letter, Repeat<Alpha>>;
using Integer = Repeat<Digit>;
using Operation = AnyOfLiterals<"+", "-", "*">;
using Assign = Char<'='>;
using Compare = AnyOfLiterals<"==", "!=", "<", "<=", ">", ">=">;
using Keyword = AnyOfLiterals<"fun", "if", "else", "for", "return">;
using Type = AnyOfLiterals<"int", "bool">;
using BracketOpen = Char<'('>;
using BracketClose = Char<')'>;
using CurlyOpen = Char<'{'>;
using CurlyClose = Char<'}'>;
using Semicolon = Char<';'>;
using Spaces = Repeat<AnyOfLiterals<" ", "\f", "\n", "\r", "\t", "\v">>;
using CommentStart = Literal<"//">;

using TestlangLexicon =
    lexing::Lexicon<Keyword, Type, Identifier, Integer, Operation, Assign,
                    Compare, BracketOpen, BracketClose, CurlyOpen, CurlyClose,
                    Semicolon, Spaces, CommentStart>;

}  // namespace

class LexingTest : public testing::Test {
   protected:
    void SetUp() override {}
    void TearDown() override {}

    std::vector<Token> Tokenize() {
        std::vector<Token> result;
        while (true) {
            result.push_back(tokenizer.GetNextToken());
            if (result.back().pattern_id == -1) {
                break;
            }
        }
        return result;
    }

    std::stringstream stream;
    Lexer<TestlangLexicon> tokenizer{stream};
};

TEST_F(LexingTest, Example) {
    stream << "int x=77;";
    std::vector<Token> tokens;
    ASSERT_NO_THROW(tokens = Tokenize());
    std::vector<std::string> expected{"int", " ", "x", "=", "77", ";"};
    ASSERT_EQ(tokens.size(), expected.size());
    for (size_t i = 0; i < tokens.size(); ++i) {
        EXPECT_EQ(tokens[i].lexeme, expected[i])
            << "Incorrect lexing at position " << i;
    }
}

TEST_F(LexingTest, CorrectPattern) {
    stream << "bool";
    std::vector<Token> tokens;
    ASSERT_NO_THROW(tokens = Tokenize());
    ASSERT_EQ(tokens.size(), 1);
    ASSERT_EQ(tokens[0].pattern_id, 1);
}

TEST_F(LexingTest, Backtracking) {
    stream << "int integer;bool boolean";
    std::vector<Token> tokens;
    ASSERT_NO_THROW(tokens = Tokenize());
    std::vector<std::string> expected{"int",  " ", "integer", ";",
                                      "bool", " ", "boolean"};
    ASSERT_EQ(tokens.size(), expected.size());
    for (size_t i = 0; i < tokens.size(); ++i) {
        EXPECT_EQ(tokens[i].lexeme, expected[i])
            << "Incorrect lexing at position " << i;
    }
    ASSERT_EQ(tokens[2].pattern_id, 2);
    ASSERT_EQ(tokens[0].pattern_id, 1);
}

TEST_F(LexingTest, CorrectProgram) {
    stream << R""""(
        fun main() {
            int x = 3;
            if (x == 7) {
                x = 5;
            } else {
                x = 3;
            }
            return 0;
        }
    )"""";
    ASSERT_NO_THROW(Tokenize());
}

TEST_F(LexingTest, IncorrectProgram) {
    stream << R""""(
        fun main() {
            int x =! 3;
            if (x == 7) {
                x = 5;
            } else {
                x = 3;
            }
            return 0;
        }
    )"""";
    ASSERT_THROW(Tokenize(), lexing::LexingError);
}

}  // namespace testing
