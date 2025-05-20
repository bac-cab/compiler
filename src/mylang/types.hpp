#pragma once

#include <llvm/IR/Type.h>

#include <cassert>
#include <format>
#include <string>
#include <vector>

#include "error.hpp"

namespace mylang {

namespace types {

enum class MyType { kUndefined, kVoid, kBool, kInt };

inline MyType FromString(const std::string& type_name) {
    if (type_name == "") {
        // this is for the cases where we will deduce the type later, or if
        // something really has no type
        return MyType::kUndefined;
    }
    if (type_name == "void") {
        return MyType::kVoid;
    }
    if (type_name == "bool") {
        return MyType::kBool;
    }
    if (type_name == "int") {
        return MyType::kInt;
    }
    throw SemanticError("Unknown type name: {}", type_name);
}

inline std::string ToString(MyType type) {
    if (type == MyType::kUndefined) {
        return "undefined";
    }
    if (type == MyType::kVoid) {
        return "void";
    }
    if (type == MyType::kBool) {
        return "bool";
    }
    if (type == MyType::kInt) {
        return "int";
    }
    assert(false);
}

struct MyFunctionType {
    bool operator==(const MyFunctionType& other) const = default;

    MyType return_type;
    std::vector<MyType> arg_types;
};

struct MyFunctionPrototype {
    bool operator==(const MyFunctionPrototype& other) const = default;

    std::string name;
    MyFunctionType type;
};

}  // namespace types

}  // namespace mylang
