#pragma once

#include <algorithm>
#include <cassert>
#include <span>
#include <string_view>

#include "util/list.hpp"
#include "util/string_literal.hpp"

namespace lexing {

namespace regex {

using util::StringLiteral;

struct Empty {};

template <char Value>
struct Char {};

template <StringLiteral Value>
struct Literal {};

template <char From, char To>
struct FromTo {
    static_assert(From <= To, "Invalid bounds");
};

template <typename... Regex>
struct Concat {};

template <typename... Regex>
struct AnyOf {};

template <StringLiteral... Values>
struct AnyOfLiterals {};

template <typename Regex>
struct Repeat {};

////////////////////////////////////////

template <typename Regex>
struct RegexSize;

template <>
struct RegexSize<Empty> {
    constexpr static size_t value = 0;
};

template <char Value>
struct RegexSize<Char<Value>> {
    constexpr static size_t value = 1;
};

template <StringLiteral Value>
struct RegexSize<Literal<Value>> {
    constexpr static size_t value = Value.size;
};

template <char From, char To>
struct RegexSize<FromTo<From, To>> {
    constexpr static size_t value = To - From + 1;
};

template <typename... Regex>
struct RegexSize<Concat<Regex...>> {
    constexpr static size_t value = (RegexSize<Regex>::value + ... + 0);
};

template <typename... Regex>
struct RegexSize<AnyOf<Regex...>> {
    constexpr static size_t value = (RegexSize<Regex>::value + ... + 0);
};

template <StringLiteral... Values>
struct RegexSize<AnyOfLiterals<Values...>> {
    constexpr static size_t value = (Values.size + ... + 0);
};

template <typename Regex>
struct RegexSize<Repeat<Regex>> {
    constexpr static size_t value = RegexSize<Regex>::value;
};

////////////////////////////////////////

namespace detail {

// "Flattening" a regex is how we call calculating the funcions `first` (which
// symbols may come first), `last` (which may come last), etc. Later we use them
// to build a DFA from the regex. Flattening consists of taking the tree of the
// regex and then calculating those functions in a bottom-up manner, so in the
// end we are left with some arrays instead of a tree, hence the naming.

using Position = int;
using Label = int;

static constexpr Label kNoLabel = -1;

static constexpr size_t kStorageSize = 300000;
using StackAlloc = util::StackAllocator<util::Node<Position>, kStorageSize>;
using PositionSet = util::List<Position, StackAlloc>;

struct Flattener {
   public:
    constexpr void Flatten(Empty) {}

    template <char Value>
    constexpr void Flatten(Char<Value>) {
        Flatten(FromTo<Value, Value>{});
    }

    template <StringLiteral Value>
    constexpr void Flatten(Literal<Value>);

    template <char From, char To>
    constexpr void Flatten(FromTo<From, To>);

    constexpr void Flatten(Concat<>) { nullable = true; }

    template <typename Head, typename... Tail>
    constexpr void Flatten(Concat<Head, Tail...>);

    constexpr void Flatten(AnyOf<>) { nullable = false; }

    template <typename Head, typename... Tail>
    constexpr void Flatten(AnyOf<Head, Tail...>);

    template <StringLiteral... Values>
    constexpr void Flatten(AnyOfLiterals<Values...>) {
        Flatten(AnyOf<Literal<Values>...>{});
    }

    template <typename Regex>
    constexpr void Flatten(Repeat<Regex>);

   public:
    StackAlloc alloc;
    PositionSet first{alloc};
    PositionSet last{alloc};
    std::span<PositionSet> follow;
    std::span<char> characters;
    std::span<Label> labels;
    bool nullable{true};
    Position start_pos;
};

////////////////////////////////////////

template <StringLiteral Value>
constexpr void Flattener::Flatten(Literal<Value>) {
    constexpr auto size = RegexSize<Literal<Value>>::value;

    if constexpr (size > 0) {
        Flatten(Concat<Char<Value.value[0]>, Literal<Value.Trim()>>{});
    }
}

template <char From, char To>
constexpr void Flattener::Flatten(FromTo<From, To>) {
    nullable = false;
    auto sz = RegexSize<FromTo<From, To>>::value;
    for (size_t i = start_pos; i < start_pos + sz; ++i) {
        first.push_back(i);
        last.push_back(i);
        follow[i] = PositionSet{alloc};
        characters[i] = From + i - start_pos;
        labels[i] = i;
    }
}

template <typename Head, typename... Tail>
constexpr void Flattener::Flatten(Concat<Head, Tail...>) {
    Flatten(Head{});

    size_t head_sz = RegexSize<Head>::value;
    Flattener tail{
        .alloc{alloc},
        .follow{follow},
        .characters{characters},
        .labels{labels},
        .start_pos = static_cast<Position>(start_pos + head_sz),
    };
    tail.Flatten(Concat<Tail...>{});

    for (auto pos : last) {
        follow[pos] += tail.first;
    }
    if (nullable) {
        first += std::move(tail.first);
        nullable = tail.nullable;
    }
    if (tail.nullable) {
        last += std::move(tail.last);
    } else {
        std::swap(last, tail.last);
        std::fill_n(labels.begin() + start_pos, head_sz, kNoLabel);
    }
}

template <typename Head, typename... Tail>
constexpr void Flattener::Flatten(AnyOf<Head, Tail...>) {
    Flatten(Head{});

    size_t head_sz = RegexSize<Head>::value;
    Flattener tail{
        .alloc{alloc},
        .follow{follow},
        .characters{characters},
        .labels{labels},
        .start_pos = static_cast<Position>(start_pos + head_sz),
    };
    tail.Flatten(AnyOf<Tail...>{});

    first += std::move(tail.first);
    last += std::move(tail.last);
    for (size_t i = start_pos; i < start_pos + head_sz; ++i) {
        if (labels[i] != kNoLabel) {
            labels[i] = sizeof...(Tail);
        }
    }
    nullable |= tail.nullable;
}

template <typename Regex>
constexpr void Flattener::Flatten(Repeat<Regex>) {
    Flatten(Regex{});

    nullable = true;
    for (auto pos : last) {
        follow[pos] += first;
    }
}

}  // namespace detail

}  // namespace regex

}  // namespace lexing
