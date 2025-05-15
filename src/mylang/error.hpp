#include "common/error.hpp"

namespace mylang {

using namespace common;

struct SemanticError : common::CompilationError {
    SemanticError(/*Location loc, */std::string msg) : CompilationError(Location{}), msg(std::move(msg)) {}

    std::string What() override {
        return "Semantic error:\n" + msg;
    }

    std::string msg;
};

}
