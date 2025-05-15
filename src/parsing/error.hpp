#pragma once

#include <string>

#include "common/error.hpp"
#include "common/location.hpp"

namespace parsing {

using namespace common;

struct SyntaxError : CompilationError {
    SyntaxError(Location loc, std::string message)
        : CompilationError(loc), message(std::move(message)) {}
    std::string What() {
        return "Syntax error:\n" + message;
        ;
    }
    std::string message;
};

}  // namespace parsing
