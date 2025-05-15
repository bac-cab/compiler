#pragma once

#include <exception>
#include <expected>
#include <ios>
#include <istream>

#include "automata.hpp"
#include "common/location.hpp"
#include "error.hpp"
#include "token.hpp"

namespace lexing {

namespace lexer {

using namespace token;
using namespace common;

class ILexer {
   public:
    virtual Token GetNextToken() = 0;
};

template <typename Lexicon>
class Lexer : public ILexer {
   public:
    Lexer(std::basic_istream<char>& input_stream)
        : input_stream_(input_stream) {
        input_stream_ >> std::noskipws;
    }

    // Returns the index of the next token in lexicon. If the end is reached,
    // returns -1. May throw.
    Token GetNextToken() override;

   private:
    automata::Automaton<Lexicon> dfa_;
    std::basic_istream<char>& input_stream_;
    Location loc{};
};

////////////////////////////////////////

template <typename Lexicon>
Token Lexer<Lexicon>::GetNextToken() {
    if (!input_stream_) {
        return Token{0, loc};
    }

    Location first = loc;
    Location last = loc;
    std::string match;
    std::optional<Token> result;
    size_t backtrack = 0;  // how many symbols ago was the last accepting state?
    for (char next_char; input_stream_ >> next_char;) {
        loc.Advance(next_char);
        ++backtrack;
        match += next_char;
        if (!dfa_.Go(next_char)) {
            break;
        }
        if (auto maybe_token = dfa_.Recognize()) {
            last = loc;
            result = maybe_token;
            backtrack = 0;
        }
    }

    while (backtrack > 0) {
        --backtrack;
        auto ch = match.back();
        match.pop_back();
        try {
            input_stream_.putback(ch);
        } catch (std::exception& e) {
            throw BufferError(loc, e);
        }
    }

    dfa_.Reset();

    if (!result) {
        input_stream_.ignore();
        throw RecognitionError(first);
    }

    loc = last;

    result->lexeme = std::move(match);
    result->location = first;
    return *result;
}

}  // namespace lexer

}  // namespace lexing
