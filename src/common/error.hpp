#pragma once

#include <string>

#include "location.hpp"

namespace common {

struct CompilationError {
    CompilationError(Location loc) : loc(loc) {}

    Location Where() { return loc; }
    virtual std::string What() = 0;

    Location loc;
};

}  // namespace common
