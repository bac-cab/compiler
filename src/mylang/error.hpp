#pragma once

#include <format>

#include "common/error.hpp"

namespace mylang {

using namespace common;

struct SemanticError : common::CompilationError {
    template <typename... Args>
    SemanticError(/*Location loc, */ std::format_string<Args...> fmt_msg, Args&&... args)
        : CompilationError(Location{}),
          msg(std::format(fmt_msg, std::forward<Args>(args)...)) {}

    std::string What() override { return std::format("Semantic error:\n{}", msg); }

    std::string msg;
};

}  // namespace mylang
