#include <gtest/gtest.h>

#include "mylang/llvm_codegen.hpp"

int main(int argc, char **argv) {
    mylang::codegen::LlvmJitCompiler::Initialize();
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
