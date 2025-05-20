#pragma once

#include <array>
#include <bitset>
#include <format>
#include <iostream>
#include <string>
#include <type_traits>
#include <utility>
#include <variant>

#include "error.hpp"
#include "grammar.hpp"
#include "lexing/lexer.hpp"
#include "lexing/token.hpp"
#include "util/typelist.hpp"

namespace parsing {

namespace parser {

using namespace lexing::token;
using namespace lexing::lexer;

namespace detail {

template <typename T, typename... Ts>
struct FilterDuplicates {
    using type = T;
};

template <template <typename...> class C, typename... Ts, typename U,
          typename... Us>
struct FilterDuplicates<C<Ts...>, U, Us...>
    : std::conditional_t<(std::is_same_v<U, Ts> || ...),
                         FilterDuplicates<C<Ts...>, Us...>,
                         FilterDuplicates<C<Ts..., U>, Us...>> {};

template <typename... Ts>
using UniqueVariant = FilterDuplicates<std::variant<>, Ts...>;

template <typename... Ts>
constexpr auto VariantFromTypelist(typelist::Typelist<Ts...>) ->
    typename UniqueVariant<Ts...>::type {}

template <typename T>
struct ValueType {
    using type = grammar::ValueType<T>;
};

template <typename Grammar>
struct LL1_Table {
    static constexpr size_t kN = typelist::size(Grammar::nonterminals);
    static constexpr size_t kT = typelist::size(Grammar::terminals);
    static constexpr auto expanded_rules =
        typelist::push_front<grammar::NoRule>(Grammar::rules);
    using ProductionVariant = decltype(VariantFromTypelist(expanded_rules));

    constexpr void CalculateNullable() {
        bool found_new;
        do {
            found_new = false;

            for (const auto& prod : Grammar::productions) {
                bool all_nullable = true;
                for (size_t i = 0; i < prod.rhs_size; ++i) {
                    if (!Grammar::IsNonterminal(i) ||
                        !nullable[prod.rhs[i] - kT]) {
                        all_nullable = false;
                        break;
                    }
                }
                bool& found = nullable[prod.lhs - kT];
                if (all_nullable && !found) {
                    found = true;
                    found_new = true;
                }
            }
        } while (found_new);
    }
    constexpr void CalculateFirst() {
        for (const auto& prod : Grammar::productions) {
            for (size_t i = 0; i < prod.rhs_size; ++i) {
                if (!Grammar::IsNonterminal(prod.rhs[i])) {
                    first[prod.lhs - kT][prod.rhs[i]] = true;
                    break;
                }
                if (!nullable[prod.rhs[i] - kT]) {
                    break;
                }
            }
        }

        bool found_new;
        do {
            found_new = false;

            for (const auto& prod : Grammar::productions) {
                for (size_t i = 0; i < prod.rhs_size; ++i) {
                    if (!Grammar::IsNonterminal(prod.rhs[i])) {
                        break;
                    }
                    found_new |=
                        (~first[prod.lhs - kT] & first[prod.rhs[i] - kT]).any();
                    first[prod.lhs - kT] |= first[prod.rhs[i] - kT];
                    if (!nullable[prod.rhs[i] - kT]) {
                        break;
                    }
                }
            }
        } while (found_new);
    }
    constexpr void CalculateFollow() {
        follow[Grammar::begin - kT][Grammar::end_of_input] = true;

        for (const auto& prod : Grammar::productions) {
            std::bitset<kT> suf_first;
            for (int i = prod.rhs_size - 1; i >= 0; --i) {
                if (!Grammar::IsNonterminal(prod.rhs[i])) {
                    suf_first.reset();
                    suf_first.set(prod.rhs[i]);
                } else {
                    follow[prod.rhs[i] - kT] |= suf_first;
                    if (!nullable[prod.rhs[i] - kT]) {
                        suf_first.reset();
                    }
                    suf_first |= first[prod.rhs[i] - kT];
                }
            }
        }

        bool found_new;
        do {
            found_new = false;

            for (const auto& prod : Grammar::productions) {
                for (int i = prod.rhs_size - 1; i >= 0; --i) {
                    if (!Grammar::IsNonterminal(prod.rhs[i])) {
                        break;
                    }
                    found_new |=
                        (~follow[prod.rhs[i] - kT] & follow[prod.lhs - kT])
                            .any();
                    follow[prod.rhs[i] - kT] |= follow[prod.lhs - kT];
                    if (!nullable[prod.rhs[i] - kT]) {
                        break;
                    }
                }
            }
        } while (found_new);
    }

    template <Index Idx>
    constexpr void PutProduction() {
        using Production = decltype(typelist::at<Idx>(Grammar::rules))::type;

        const auto& prod = Grammar::productions[Idx];

        bool rhs_nullable = true;
        std::bitset<kT> rhs_first;
        for (size_t i = 0; i < prod.rhs_size; ++i) {
            if (!Grammar::IsNonterminal(prod.rhs[i])) {
                rhs_first.reset();
                rhs_first.set(prod.rhs[i]);
                rhs_nullable = false;
                break;
            } else {
                rhs_first |= first[prod.rhs[i] - kT];
                if (!nullable[prod.rhs[i] - kT]) {
                    rhs_nullable = false;
                    break;
                }
            }
        }
        if (rhs_nullable) {
            rhs_first |= follow[prod.lhs - kT];
        }
        for (size_t i = 0; i < kT; ++i) {
            if (rhs_first[i]) {
                if (table[prod.lhs - kT][i].index() != 0) {
                    throw "Conflict found during table construction";
                }
                table[prod.lhs - kT][i].template emplace<Production>();
            }
        }
    }

    template <Index Idx>
    constexpr void PutProductionsFrom() {
        if constexpr (Idx >= typelist::size(Grammar::rules)) {
            return;
        } else {
            PutProduction<Idx>();
            PutProductionsFrom<Idx + 1>();
        }
    }

    constexpr LL1_Table() {
        CalculateNullable();
        CalculateFirst();
        CalculateFollow();

        for (size_t i = 0; i < kN; ++i) {
            for (size_t j = 0; j < kT; ++j) {
                table[i][j] = grammar::NoRule{};
            }
        }

        PutProductionsFrom<0>();
    }

    const auto& operator[](size_t idx) const { return table[idx - kT]; }

    std::array<bool, kN> nullable{};
    std::array<std::bitset<kT>, kN> first{};
    std::array<std::bitset<kT>, kN> follow{};
    std::array<std::array<ProductionVariant, kT>, kN> table;
};

}  // namespace detail

template <typename Grammar>
class Parser {
    template <Index Idx>
    using ReturnType =
        typename decltype(at<Idx>(Grammar::all_symbols))::type::ValueType;

    constexpr static auto value_types =
        typelist::transform<detail::ValueType>(Grammar::all_symbols);
    using ValueVariant = decltype(detail::VariantFromTypelist(value_types));
    using ProductionVariant = detail::LL1_Table<Grammar>::ProductionVariant;

    constexpr static detail::LL1_Table<Grammar> table;

   public:
    Parser(ILexer& tokenizer) : tokenizer(tokenizer) {}

    template <typename Symbol = Grammar::Begin>
    auto Parse() {
        return std::get<grammar::ValueType<Symbol>>(ParseOne<Symbol>());
    }

    bool Done() { return PeekNext().pattern_id == 0; }

   private:
    template <typename Symbol>
    auto ParseOne() -> ValueVariant {
        constexpr static auto idx = Grammar::template GetIndex<Symbol>();
        if constexpr (Grammar::IsNonterminal(idx)) {
            const auto& nxt = PeekNext();
            return std::visit(
                [this, loc = nxt.location]<typename Production>(
                    Production) -> ValueVariant {
                    using SymbolValueType = grammar::ValueType<Symbol>;
                    using Lhs = Production::Left;
                    using Rhs = Production::Right;
                    if constexpr (std::is_same_v<Production, grammar::NoRule>) {
                        std::string msg = std::format(
                            "Coudn't parse symbol: {}", Symbol::name);
                        throw SyntaxError(loc, msg);
                    }
                    if constexpr (!std::is_same_v<Lhs, Symbol>) {
                        // This should not be reachable
                        assert(false);
                    } else {
                        using ReturnType = decltype(typelist::apply(
                            [this](auto... args) {
                                auto results = std::tuple{std::get<
                                    grammar::ValueType<decltype(args)>>(
                                    this->ParseOne<decltype(args)>())...};
                                return std::apply(Production::Act, results);
                            },
                            Rhs{}));
                        static_assert(
                            std::is_constructible_v<SymbolValueType,
                                                    ReturnType>,
                            "The value type should be constructible from "
                            "the "
                            "return type of the semantic action!");
                        return ValueVariant(
                            std::in_place_type<SymbolValueType>,
                            typelist::apply(
                                [this](auto... args) {
                                    auto results = std::tuple{std::get<
                                        grammar::ValueType<decltype(args)>>(
                                        this->ParseOne<decltype(args)>())...};
                                    return std::apply(Production::Act, results);
                                },
                                Rhs{}));
                    }
                },
                table[idx][nxt.pattern_id]);
        } else {
            Token nxt = GetNext();
            if (nxt.pattern_id != idx) {
                // In case we can't parse, just advance the token by one so we
                // will not get stuck
                next_token.reset();
                std::string msg =
                    std::format("Couldn't parse token (expected {}, got {})",
                                idx, nxt.pattern_id);
                throw SyntaxError(nxt.location, msg);
            }
            if constexpr (std::is_same_v<grammar::ValueType<Symbol>,
                                         grammar::None>) {
                return ValueVariant(std::in_place_type<grammar::None>);
            } else {
                return ValueVariant(
                    std::in_place_type<grammar::ValueType<Symbol>>,
                    grammar::FromToken<Symbol>(std::move(nxt)));
            }
        }
    }

    const Token& PeekNext() {
        if (!next_token) {
            next_token = tokenizer.GetNextToken();
        }
        return *next_token;
    }

    Token GetNext() {
        if (!next_token) {
            next_token = tokenizer.GetNextToken();
        }
        Token token = *std::move(next_token);
        next_token.reset();
        if (token.pattern_id == 0) {
            // the end has been reached
            done = true;
        }
        return token;
    }

    std::optional<Token> next_token;
    ILexer& tokenizer;
    bool done{false};
};

}  // namespace parser

}  // namespace parsing
