#pragma once

#include <cstdint>

namespace common {

struct Location {
    uint32_t line{1};
    uint32_t position{1};

    void Advance(char ch);
    bool operator ==(const Location&) const = default;
};

inline void Location::Advance(char ch) {
    if (ch == '\n') {
        ++line;
        position = 1;
    } else {
        ++position;
    }
}

}  // namespace common
