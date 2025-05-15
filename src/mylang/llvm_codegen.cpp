#include "llvm_codegen.hpp"

#include <llvm/ADT/APInt.h>
#include <llvm/ADT/IntrusiveRefCntPtr.h>
#include <llvm/ExecutionEngine/Orc/Core.h>
#include <llvm/ExecutionEngine/Orc/ThreadSafeModule.h>
#include <llvm/IR/BasicBlock.h>
#include <llvm/IR/Constants.h>
#include <llvm/IR/DerivedTypes.h>
#include <llvm/IR/Function.h>
#include <llvm/IR/IRBuilder.h>
#include <llvm/IR/LLVMContext.h>
#include <llvm/IR/Module.h>
#include <llvm/IR/Type.h>
#include <llvm/IR/Verifier.h>
#include <llvm/Support/Error.h>
#include <llvm/Support/TargetSelect.h>

#include <format>
#include <map>
#include <memory>

#include "ast.hpp"
#include "error.hpp"
#include "util/overloads.hpp"

extern "C" {
    void print(int x) {
        printf("%d\n", x);
    }
}

namespace mylang {

namespace codegen {

using namespace ast;
using namespace llvm;

Function* LlvmJitCompiler::DeclareFunction(std::string fun_name,
                                           FunctionType* ftype) {
    assert(module && "Trying to declare function without a module");

    return Function::Create(ftype, Function::ExternalLinkage, fun_name,
                            module.get());
}

void LlvmJitCompiler::Initialize() {
    InitializeNativeTarget();
    InitializeNativeTargetAsmPrinter();
}

Value* LlvmJitCompiler::Codegen(Ptr<AbstractNode> node) {
    const auto visitor = overloads{
        [this](const BlockNode& node) -> Value* {
            if (node.first) {
                Codegen(node.first);
            }
            if (node.next) {
                Codegen(node.next);
            }
            return nullptr;
        },

        [](const ExpressionListNode&) -> Value* { return nullptr; },

        [this](const BinaryOperationNode& node) -> Value* {
            Value* lhs = Codegen(node.lhs);
            Value* rhs = Codegen(node.rhs);

            switch (node.oper) {
                case '+':
                    return builder->CreateAdd(lhs, rhs, "addtmp");
                case '*':
                    return builder->CreateMul(lhs, rhs, "multmp");
                default:
                    throw SemanticError(
                        std::format("Invalid operator {}", node.oper));
            }
        },

        [this](const AssignmentNode& node) -> Value* {
            vars[node.lhs] = Codegen(node.rhs);
            return nullptr;
        },

        [this](const IdNode& node) -> Value* {
            if (Value* a = vars[node.id]) {
                return a;
            }
            throw SemanticError(std::format("Unknown variable : {}", node.id));
        },

        [this](const ConstantNode& node) -> Value* {
            return ConstantInt::get(*ctx, APInt(32, node.value));
        },

        [this](const CallNode& node) -> Value* {
            std::vector<Value*> args;
            auto arg = node.args;
            while (arg) {
                args.push_back(Codegen(arg->first));
                arg = arg->next;
            }

            Function* fun = module->getFunction(node.fun_name);
            if (!fun) {
                std::vector<Type*> types(args.size(), Type::getInt32Ty(*ctx));
                FunctionType* ftype =
                    FunctionType::get(Type::getVoidTy(*ctx), types, false);
                fun = DeclareFunction(node.fun_name, ftype);
                assert(fun);
            }

            if (args.size() != fun->arg_size()) {
                throw SemanticError(std::format(
                    "Function {} takes {} arguments, but {} were given",
                    node.fun_name, fun->arg_size(), args.size()));
            }

            return builder->CreateCall(fun, args);
        },

        [this](const FunNode& node) -> Value* {
            auto fun_name = node.IsAnonymous() ? kAnonFunName : node.fun_name;
            NewModule(fun_name);

            std::vector<Type*> types(node.arg_names.size(),
                                     Type::getInt32Ty(*ctx));
            FunctionType* fun_type =
                FunctionType::get(Type::getVoidTy(*ctx), types, false);

            Function* fun = Function::Create(
                fun_type, Function::ExternalLinkage, fun_name, module.get());

            auto arg_iter = fun->args().begin();
            for (const auto& name : node.arg_names) {
                arg_iter->setName(name);
                ++arg_iter;
            }

            BasicBlock* BB = BasicBlock::Create(*ctx, "entry", fun);
            builder->SetInsertPoint(BB);

            for (auto& arg : fun->args()) {
                vars[std::string(arg.getName())] = &arg;
            }

            if (node.body) {
                Value* ret = Codegen(node.body);
                builder->CreateRet(ret);
            } else {
                builder->CreateRet(nullptr);
            }

            verifyFunction(*fun, &errs());

            CompileModule(node.IsAnonymous());

            return fun;
        },
    };
    return std::visit(visitor, node->GetVariant());
}

void LlvmJitCompiler::NewModule(std::string name) {
    ctx = std::make_unique<LLVMContext>();
    module = std::make_unique<Module>(name, *ctx);
    builder = std::make_unique<IRBuilder<>>(*ctx);

    if (name == kAnonFunName) {
        // Remove the previous anonymous function
        cantFail(resource_tracker->remove());
        resource_tracker = jit->getMainJITDylib().createResourceTracker();
    }
}

void LlvmJitCompiler::CompileModule(bool anon) {
    // Let's also print the IR
    module->print(errs(), nullptr);

    auto ts_module = orc::ThreadSafeModule(std::move(module), std::move(ctx));
    if (auto err =
            anon ? jit->addIRModule(resource_tracker, std::move(ts_module))
                 : jit->addIRModule(std::move(ts_module))) {
        auto msg = std::format("Failed to add module to LLJIT:\n{}",
                               toString(std::move(err)));
        throw SemanticError(std::move(msg));
    }
}

void LlvmJitCompiler::Compile(Ptr<FunNode> node) {
    Codegen(node);

    // If the top-level statement is an expression, we compile it as an
    // anonymous function, and then evaluate it:
    if (node->IsAnonymous()) {
        auto fun = jit->lookup(kAnonFunName);
        if (!fun) {
            auto err = toString(fun.takeError());
            auto msg = std::format("Failed to look up function:\n{}", err);
            throw SemanticError(msg);
        }
        auto fun_ptr = fun->toPtr<void (*)()>();
        fun_ptr();
    }
}

}  // namespace codegen

}  // namespace mylang
