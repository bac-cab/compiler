#pragma once

#include <string>

#include "common/error.hpp"
#include "common/location.hpp"

namespace lexing {

using namespace common;

struct LexingError : CompilationError {
    LexingError(Location loc) : CompilationError(loc) {}
};

class BufferError : LexingError {
   public:
    BufferError(Location loc, std::exception& e)
        : LexingError(loc), underlying_error(e) {}

    std::string What() final {
        return "Could not read from the buffer:\n" +
               std::string(underlying_error.what());
    }

   private:
    std::exception underlying_error;
};

struct RecognitionError : LexingError {
    RecognitionError(Location loc) : LexingError(loc) {}
    std::string What() final { return "Could not recognize input"; };
};

}  // namespace lexing
