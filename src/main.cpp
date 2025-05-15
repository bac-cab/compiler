#include <format>
#include <iostream>

#include "common/error.hpp"
#include "common/location.hpp"
#include "mylang/grammar.hpp"
#include "mylang/lexicon.hpp"
#include "mylang/llvm_codegen.hpp"
#include "mylang/pretty_print.hpp"

using namespace mylang;
using namespace codegen;

int main() {
    MyLexer lexer(std::cin);
    MyParser parser(lexer);
    LlvmJitCompiler::Initialize();
    LlvmJitCompiler jit;
    while (true) {
        std::cout << ">>> ";
        try {
            Ptr<FunNode> ast = parser.Parse<TopLevelStatement>();
            ast::PrettyPrint(ast);
            jit.Compile(ast);
        } catch (common::CompilationError& err) {
            auto loc = err.Where();
            std::cerr << std::format("Compilation error (at {}:{}):\n{}\n",
                                     loc.line, loc.position, err.What());
            std::cin.clear();
        }
    }
}
