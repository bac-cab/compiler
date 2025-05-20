#!/bin/bash

./bin/compiler $1
clang llvm_bin/ir.ll build/src/stdlib/libstdlib.a -o bin/a.out
