#pragma once

#include <string>

#include "common/location.hpp"

namespace lexing {

namespace token {

struct Token {
    int pattern_id;
    common::Location location;
    std::string lexeme{};
};

}  // namespace token

}  // namespace lexing
