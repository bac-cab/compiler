# Mylang compiler #

This is a study project. It features a compiler for Mylang, an imperative programming language. It was originally done in Spring 2025, and I occasionally return to it to improve some things.

## Internals

The compiler is written in C++ and uses LLVM for code generation. It features the following components:

- *Lexer*: a deterministic finite automaton is generated from the description of all the tokens provided by the user. To avoid runtime overhead or bespoke DSL for lexing rules (as in Flex), we generate the automata completely in compile-time using C++ constexpr features
- *Parser*: similarly to the lexer, parsing rules are generated in compile-time. For parsing, we employ the LL-1 algorithm in this project
- *Code generation*: once a syntax tree is obtained, it is traversed and LLVM IR is emitted
- *Native code emission and linking*: LLVM lowers the IR, emits the native code, and clang links the object with the standard library. This is all done by the compiler program itself

## Mylang language

Currently the language is very simple, it has only the signed integer type, arithmetic expressions, function calls (including i/o in the standard library), and if/else statements. Here's an example program in Mylang:

```mylang
fun factorial(n) -> int {
    let result = 1;
    if (n) {
        n * factorial(n - 1) -> result;
    }
    ret result;
}

fun main() -> int {
    let n = input();
    let result = factorial(n);
    print(result);
    ret 0;
}

```

## Compiling and running

To build the compiler executable:
```bash
./build.sh
```

To run the compiler on a program (e.g., sum.myl):
```bash
./bin/compiler tests/mylang/sum.myl bin/a.out
./bin/a.out
```
