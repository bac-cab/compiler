#pragma once

#include "regex.hpp"
#include "util/typelist.hpp"

namespace lexing {

struct EndOfInput {};

template <typename... Patterns>
struct Lexicon {
    using List = typelist::Typelist<EndOfInput, Patterns...>;
    using Pattern = regex::AnyOf<Patterns...>;
    constexpr static size_t Size = sizeof...(Patterns);
};

}  // namespace lexing
