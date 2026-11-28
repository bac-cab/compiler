#pragma once

#include <llvm/IR/DerivedTypes.h>
#include <llvm/IR/LLVMContext.h>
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

inline llvm::Type* TypeToLlvm(llvm::LLVMContext* ctx, MyType type) {
    if (type == MyType::kUndefined) {
        return nullptr;
    }
    if (type == MyType::kVoid) {
        return llvm::Type::getVoidTy(*ctx);
    }
    if (type == MyType::kBool) {
        return llvm::Type::getInt1Ty(*ctx);
    }
    if (type == MyType::kInt) {
        return llvm::Type::getInt32Ty(*ctx);
    }
    return nullptr;
}

struct MyFunctionType {
    bool operator==(const MyFunctionType& other) const = default;

    MyType return_type;
    std::vector<MyType> arg_types;
};

inline llvm::FunctionType* FunctionTypeToLlvm(llvm::LLVMContext* ctx,
                                              MyFunctionType fun_type) {
    llvm::Type* ret_type = TypeToLlvm(ctx, fun_type.return_type);
    std::vector<llvm::Type*> arg_types;
    for (auto arg_type : fun_type.arg_types) {
        arg_types.push_back(TypeToLlvm(ctx, arg_type));
    }
    return llvm::FunctionType::get(ret_type, arg_types, false);
}

struct MyFunctionPrototype {
    bool operator==(const MyFunctionPrototype& other) const = default;

    std::string name;
    MyFunctionType type;
};

}  // namespace types

}  // namespace mylang
