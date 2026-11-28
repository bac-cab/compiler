#pragma once

#include "lexing/lexer.hpp"
#include "lexing/lexicon.hpp"
#include "lexing/regex.hpp"
#include "lexing/token.hpp"

namespace mylang {

using namespace lexing::lexer;
using namespace lexing::regex;
using namespace lexing::token;

using Letter = AnyOf<FromTo<'a', 'z'>, FromTo<'A', 'Z'>, Char<'_'>>;
using Digit = FromTo<'0', '9'>;
using Alpha = AnyOf<Letter, Digit>;
using Identifier = Concat<Letter, Repeat<Alpha>>;
using Integer = Repeat<Digit>;
using Assign = Char<'='>;
using Mult = Char<'*'>;
using Div = Char<'/'>;
using Plus = Char<'+'>;
using Minus = Char<'-'>;
using And = Char<'&'>;
using Or = Char<'|'>;
using Negate = Char<'!'>;
using Compare = AnyOfLiterals<"==", "!=", "<", "<=", ">", ">=">;
using LeftArrow = Literal<"<-">;
using RightArrow = Literal<"->">;
using If = Literal<"if">;
using Else = Literal<"else">;
using Let = Literal<"let">;
using Ret = Literal<"ret">;
using Function = Literal<"fun">;
using Type = AnyOfLiterals<"int", "bool", "void">;
using BracketOpen = Char<'('>;
using BracketClose = Char<')'>;
using CurlyOpen = Char<'{'>;
using CurlyClose = Char<'}'>;
using Semicolon = Char<';'>;
using Space = AnyOfLiterals<" ", "\f", "\r", "\t", "\v">;
using Newline = Char<'\n'>;
using CommentStart = Literal<"//">;
using Comma = Char<','>;

using MyLexicon =
    lexing::Lexicon<If, Else, Function, Let, Ret, Type, Identifier, Integer,
                    Assign, RightArrow, Plus, Minus, Mult, Div, And, Or, Negate,
                    Compare, BracketOpen, BracketClose, CurlyOpen, CurlyClose,
                    Semicolon, Space, Newline, CommentStart, Comma>;

struct MyLexer : public Lexer<MyLexicon> {
    using Parent = Lexer<MyLexicon>;

    MyLexer(std::basic_istream<char>& in) : Parent(in) {}

    template <typename Pattern>
    static bool IsSame(const Token& token) {
        constexpr static size_t patttern_id =
            typelist::find<Pattern>(MyLexicon::List{});
        return token.pattern_id == patttern_id;
    }

    Token GetNextToken() {
        Token result;
        bool in_comment = false;
        do {
            result = Parent::GetNextToken();
            if (IsSame<CommentStart>(result)) {
                in_comment = true;
            }
            if (IsSame<Newline>(result)) {
                in_comment = false;
            }
        } while (in_comment || IsSame<Newline>(result) ||
                 IsSame<Space>(result));
        return result;
    }
};

}  // namespace mylang
