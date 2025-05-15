#pragma once

#include <array>
#include <cstdint>
#include <type_traits>

#include "lexing/lexicon.hpp"
#include "lexing/token.hpp"
#include "util/string_literal.hpp"
#include "util/typelist.hpp"

namespace parsing {

using Index = int;

namespace grammar {

using lexing::token::Token;
using typelist::Typelist;

struct None {
    None(...) {}
};

template <typename T>
struct NotNone {
    constexpr static bool value = !std::is_same_v<T, None>;
};

template <typename Terminal>
auto FromToken(Token token);

template <util::StringLiteral id, typename T>
struct Nonterminal;

namespace detail {

template <typename T>
auto TestValueType(int, int) -> typename T::NonterminalValueType {};

template <typename T>
auto TestValueType(int, ...) -> decltype(FromToken<T>(Token{})) {};

template <typename T>
auto TestValueType(...) -> None {};

}  // namespace detail

template <typename T>
using ValueType = decltype(detail::TestValueType<T>(0, 0));

template <auto T>
struct Constant {
    decltype(T) operator()(...) const { return T; }
};

template <util::StringLiteral id, typename T>
struct Nonterminal {
    using NonterminalValueType = T;
    static constexpr std::string name = id.value;

    template <typename... Rhs>
    struct Produce {
        using Left = Nonterminal;
        using Right = Typelist<Rhs...>;
        // The following is the semantic action taken by default: take the first
        // argument that is not None, and pass it forward
        static T Act(ValueType<Rhs>... rhs) {
            if constexpr (std::is_same_v<T, None>) {
                return None{};
            } else {
                constexpr static auto arg_list =
                    typelist::Typelist<decltype(rhs)...>{};
                constexpr static size_t first_arg =
                    typelist::find_if<NotNone>(arg_list);

                static_assert(first_arg < sizeof...(rhs));

                return std::get<first_arg>(
                    std::tuple{std::forward<ValueType<Rhs>>(rhs)...});
            }
        }

        template <auto fun>
        struct AndThen {
            using Left = Nonterminal;
            using Right = Typelist<Rhs...>;
            // A custom semantic action
            static T Act(ValueType<Rhs>... rhs) {
                return fun(std::forward<ValueType<Rhs>>(rhs)...);
            }
        };
    };
};

// This is the default record in the LL1 table. If encountered, it means no rule
// exists and there is an error.
struct NoRule {
    using Left = None;
    using Right = typelist::Typelist<>;
};

constexpr static size_t MAX_PRODUCTION_SIZE = 32;

template <typename T>
struct StartWith {};

template <typename Ns, typename Ts, typename Rs, typename S>
struct Grammar {
    constexpr static Ts terminals;
    constexpr static Ns nonterminals;
    constexpr static Typelist all_symbols =
        typelist::concat(terminals, nonterminals);
    constexpr static Rs rules;

    template <typename T>
    constexpr static Index GetIndex() {
        return typelist::find<T>(all_symbols);
    }

    using Begin = S;

    constexpr static Index begin = GetIndex<S>();
    constexpr static Index end_of_input = GetIndex<lexing::EndOfInput>();

    constexpr Grammar() {}

    struct Production {
        Index lhs;
        // this could be std::inplace_vector
        std::array<Index, MAX_PRODUCTION_SIZE> rhs{};
        uint8_t rhs_size{0};
        constexpr void AddRhs(Index idx) { rhs[rhs_size++] = idx; }
    };

    constexpr static bool IsNonterminal(Index idx) {
        return idx >= (Index)typelist::size(terminals);
    }

    template <typename P>
    constexpr static Production ConvertProduction(P) {
        using Lhs = typename P::Left;
        using Rhs = typename P::Right;
        Production prod{
            .lhs{GetIndex<Lhs>()},
        };

        if (prod.lhs == typelist::size(all_symbols)) {
            throw "The left side of a production is not a nonterminal symbol";
        }

        typelist::apply(
            [&prod](auto... args) {
                (prod.AddRhs(GetIndex<decltype(args)>()), ...);
            },
            Rhs{});
        return prod;
    }

    constexpr static auto productions = typelist::apply(
        [](auto... args) {
            return std::array<Production, typelist::size(rules)>{
                ConvertProduction(args)...};
        },
        rules);
};

}  // namespace grammar

}  // namespace parsing
