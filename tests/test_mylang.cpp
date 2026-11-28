#include <gtest/gtest.h>

#include <sstream>

#include "common/error.hpp"
#include "mylang/grammar.hpp"
#include "mylang/lexicon.hpp"
#include "mylang/llvm_codegen.hpp"

using namespace mylang;
using namespace codegen;

class MylangTest : public testing::Test {
   protected:
    void SetUp() override {}
    void TearDown() override {}

    void ReadEvaluatePrint() {
        try {
            while (!parser.Done()) {
                Ptr<FunNode> ast = parser.Parse<TopLevelStatement>();
                shell.EvaluateAndPrint(ast);
            }

        } catch (CompilationError& ce) {
            std::cerr << std::format("{} ({}:{})\n", ce.What(), ce.Where().line,
                                     ce.Where().position);
            throw &ce;
        }
    }

    std::stringstream in;
    std::stringstream out;
    MyLexer lexer{in};
    MyParser parser{lexer};
    ReplShell shell{out};
};

TEST_F(MylangTest, TwoPlusTwo) {
    in << "2 + 2;";
    ReadEvaluatePrint();
    int result;
    out >> result;
    EXPECT_EQ(result, 4);
}

TEST_F(MylangTest, ExternalFunction) {
    in << "incr(36);";
    ReadEvaluatePrint();
    int result;
    out >> result;
    EXPECT_EQ(result, 37);
}

TEST_F(MylangTest, TwoFunctions) {
    in << R"(
        fun id(a) -> int {
            ret a;
        }
        fun second(a, b) -> int {
            ret id(b);
        }
        id(1);
        second(2, 3);
        )";
    ReadEvaluatePrint();
    int result;
    out >> result;
    EXPECT_EQ(result, 1);
    out >> result;
    EXPECT_EQ(result, 3);
}

TEST_F(MylangTest, AdditionFunction) {
    in << R"(
        fun add(a, b) -> int {
            ret a + b;
        }
        add(1, 2);
        add(3, 4);
        )";
    ReadEvaluatePrint();
    int result;
    out >> result;
    EXPECT_EQ(result, 3);
    out >> result;
    EXPECT_EQ(result, 7);
}

TEST_F(MylangTest, Assignment) {
    in << R"(
        fun sum_squares(a, b) -> int {
            let x = 0;
            a * a -> x;
            x + b * b -> x;
            ret x;
        }
        sum_squares(1, 2);
        sum_squares(3, 4);
        )";
    ReadEvaluatePrint();
    int result;
    out >> result;
    EXPECT_EQ(result, 5);
    out >> result;
    EXPECT_EQ(result, 25);
}

TEST_F(MylangTest, SideEffects) {
    in << R"(
        fun mul(a, b) -> int {
            let result = a * b;
            print(result);
            ret result;
        }
        mul(1, 2);
        )";
    ReadEvaluatePrint();
    int result;
    out >> result;
    EXPECT_EQ(result, 2);
}

TEST_F(MylangTest, IfElse) {
    in << R"(
        fun foo(a) -> int {
            if (a) {
                ret a;
            } else {
                ret 1;
            }
        }
        foo(0);
        foo(1);
        foo(2);
        )";
    ReadEvaluatePrint();
    int result;
    out >> result;
    EXPECT_EQ(result, 1);
    out >> result;
    EXPECT_EQ(result, 1);
    out >> result;
    EXPECT_EQ(result, 2);
}
