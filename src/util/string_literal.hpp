#pragma once

#include <algorithm>
#include <cstddef>
#include <string_view>

namespace util {

template <size_t N>
struct StringLiteral {
    static_assert(N > 0);
    constexpr static size_t size = N - 1;

    constexpr StringLiteral(const char (&str)[N]) {
        std::copy(str, str + N, value);
    }
    constexpr StringLiteral(std::string_view str) {
        std::copy(str.begin(), str.end(), value);
    }

    // an' please your honour!
    constexpr auto Trim() const {
        std::string_view view(value);
        view.remove_prefix(1);
        return StringLiteral<N - 1>(view);
    }

    char value[N]{};
};

}  // namespace util
