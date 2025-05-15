#pragma once

#include <array>
#include <cstddef>
#include <optional>
#include <vector>

#include "regex.hpp"
#include "token.hpp"

namespace lexing {

namespace automata {

constexpr size_t MAX_CHAR = 128;
constexpr size_t MAX_STATES = 8192;

// a DFA represented by a table (States x Chars), built at compile-time
template <typename Lexicon>
struct Skeleton {
   public:
    using Pattern = Lexicon::Pattern;
    using Label = regex::detail::Label;
    using Position = regex::detail::Position;
    using PositionSet = regex::detail::PositionSet;
    using State = int;

    constexpr static State kNoState = -1;
    constexpr static Label kNoLabel = regex::detail::kNoLabel;

    constexpr Skeleton();

   public:
    // labels help us identify which of the patterns was matched.
    // each label corresponds to an accepting state (in an imaginary NFA).
    // these functions translate between them.
    // now, if a state of our DFA contains them, it is accepting,
    // and its label is the smallest (of the highest priority) of such accepting
    // positions.
    constexpr static Position EncodeAcceptPosition(Label l) {
        return l + MAX_STATES;
    }
    constexpr static Label DecodeAcceptPosition(Position p) {
        return p - MAX_STATES;
    }
    constexpr static bool IsAccepting(Position p) {
        return (p >= (Position)MAX_STATES);
    }

    size_t n_states_{0};
    std::array<std::array<State, MAX_CHAR>, MAX_STATES> transitions_{};
    std::array<Label, MAX_STATES> state_labels_{};
};

// Automaton = Skeleton + State
template <typename Lexicon>
class Automaton {
   public:
    using State = Skeleton<Lexicon>::State;
    constexpr static State kStartState = 0;

    bool Go(char ch);
    std::optional<token::Token> Recognize() const;
    void Reset();

   private:
    static constexpr Skeleton<Lexicon> skeleton_{};
    State state_{kStartState};
};

////////////////////////////////////////

template <typename Lexicon>
constexpr Skeleton<Lexicon>::Skeleton() {
    constexpr static size_t N = regex::RegexSize<Pattern>::value;
    std::array<PositionSet, N> follow;
    std::array<char, N> characters;
    std::array<Label, N> labels;

    util::StackStorage<util::Node<Position>, regex::detail::kStorageSize>
        storage;
    regex::detail::StackAlloc alloc(&storage);

    auto flat = regex::detail::Flattener{
        .alloc{alloc},
        .follow{follow},
        .characters{characters},
        .labels{labels},
        .nullable{false},
        .start_pos = 0,
    };
    flat.Flatten(Pattern{});

    // TODO: rewrite with constexpr std::map in 2030
    std::array<std::vector<Position>, MAX_STATES> reached_states;
    std::array<std::vector<Position>, MAX_CHAR> next;

    for (auto x : flat.first) {
        reached_states[0].push_back(x);
    }
    n_states_ = 1;

    for (size_t i = 0; i < n_states_; ++i) {
        if (i >= MAX_STATES) {
            throw "Oops!..";
        }

        next.fill({});

        state_labels_[i] = kNoLabel;

        for (auto pos : reached_states[i]) {
            if (IsAccepting(pos)) {
                if (state_labels_[i] == -1 ||
                    DecodeAcceptPosition(pos) < state_labels_[i]) {
                    state_labels_[i] = DecodeAcceptPosition(pos) + 1;
                }
                continue;
            }
            char ch = flat.characters[pos];
            for (auto x : flat.follow[pos]) {
                next[ch].push_back(x);
            }
            if (flat.labels[pos] != kNoLabel) {
                auto label = flat.labels[pos];
                next[ch].push_back(
                    EncodeAcceptPosition(Lexicon::Size - label - 1));
            }
        }
        for (size_t ch = 0; ch < MAX_CHAR; ++ch) {
            if (!next[ch].empty()) {
                std::sort(next[ch].begin(), next[ch].end());
                next[ch].erase(std::unique(next[ch].begin(), next[ch].end()),
                               next[ch].end());

                auto it =
                    std::find(reached_states.begin(),
                              reached_states.begin() + n_states_, next[ch]);
                if (it == reached_states.begin() + n_states_) {
                    reached_states[n_states_++] = next[ch];
                }
                transitions_[i][ch] = it - reached_states.begin();
            } else {
                transitions_[i][ch] = kNoState;
            }
        }
    }
}

template <typename Lexicon>
bool Automaton<Lexicon>::Go(char ch) {
    assert(0 <= ch && (size_t)ch < MAX_CHAR);

    State next = skeleton_.transitions_[state_][(size_t)ch];
    if (next == Skeleton<Lexicon>::kNoState) {
        return false;
    }

    state_ = next;
    return true;
}

template <typename Lexicon>
std::optional<token::Token> Automaton<Lexicon>::Recognize() const {
    auto label = skeleton_.state_labels_[state_];
    if (label != skeleton_.kNoLabel) {
        return token::Token{.pattern_id = label, .location{}};
    }
    return std::nullopt;
}

template <typename Lexicon>
void Automaton<Lexicon>::Reset() {
    state_ = kStartState;
}

}  // namespace automata

}  // namespace lexing
