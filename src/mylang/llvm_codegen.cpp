#include "llvm_codegen.hpp"

#include <llvm/ADT/APInt.h>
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
#include <memory>

#include "ast.hpp"
#include "error.hpp"
#include "mylang/types.hpp"
#include "type_visitor.hpp"
#include "util/overloads.hpp"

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

void LlvmJitCompiler::ImportStandardFunctions() {
    assert(ctx);
    std::vector<Type*> types{Type::getInt32Ty(*ctx)};
    symbol_table.AddFunction(
        "print",
        types::MyFunctionType(types::MyType::kVoid, {types::MyType::kInt}));
    symbol_table.AddFunction("input",
                             types::MyFunctionType(types::MyType::kInt, {}));
    symbol_table.AddFunction(
        "incr",
        types::MyFunctionType(types::MyType::kInt, {types::MyType::kInt}));
}

using namespace types;

Type* LlvmJitCompiler::TypeToLlvm(types::MyType type) {
    if (type == MyType::kUndefined) {
        return nullptr;
    }
    if (type == MyType::kVoid) {
        return Type::getVoidTy(*ctx);
    }
    if (type == MyType::kBool) {
        return Type::getInt1Ty(*ctx);
    }
    if (type == MyType::kInt) {
        return Type::getInt32Ty(*ctx);
    }
    assert(false);
}

FunctionType* LlvmJitCompiler::FunctionTypeToLlvm(MyFunctionType fun_type) {
    Type* ret_type = TypeToLlvm(fun_type.return_type);
    std::vector<Type*> arg_types;
    for (auto arg_type : fun_type.arg_types) {
        arg_types.push_back(TypeToLlvm(arg_type));
    }
    return FunctionType::get(ret_type, arg_types, false);
}

AllocaInst* LlvmJitCompiler::CreateEntryBlockAlloca(Function* fun,
                                                    StringRef name) {
    IRBuilder<> tmp_builder(&fun->getEntryBlock(),
                            fun->getEntryBlock().begin());
    return tmp_builder.CreateAlloca(Type::getInt32Ty(*ctx), nullptr, name);
}

Value* LlvmJitCompiler::Codegen(Ptr<INode> node) {
    const auto visitor = overloads{
        [this](const BlockNode& node) -> Value* {
            for (auto stmt : node.stmts) {
                Codegen(stmt);
            }
            if (!node.ret || GetType(node.ret, symbol_table) == MyType::kVoid) {
                builder->CreateRetVoid();
            } else {
                builder->CreateRet(Codegen(node.ret));
            }
            return nullptr;
        },

        [](const ExpressionListNode&) -> Value* { return nullptr; },

        [this](const BinaryOperationNode& node) -> Value* {
            auto _ = [&node, this](MyType type) {
                auto left_type = types::GetType(node.lhs, symbol_table);
                auto right_type = types::GetType(node.rhs, symbol_table);
                if (left_type != type || right_type != type) {
                    throw SemanticError(
                        "Invalid operands to binary operator {} (types: {} and "
                        "{}, expected type {})",
                        node.oper, ToString(left_type), ToString(right_type),
                        ToString(type));
                }
            };

            Value* lhs = Codegen(node.lhs);
            Value* rhs = Codegen(node.rhs);

            switch (node.oper) {
                case '+':
                    // check_types(types::MyType::kInt);
                    return builder->CreateAdd(lhs, rhs, "addtmp");
                case '*':
                    // check_types(types::MyType::kInt);
                    return builder->CreateMul(lhs, rhs, "multmp");
                default:
                    throw SemanticError("Invalid operator {}", node.oper);
            }
        },

        [this](const AssignmentNode& node) -> Value* {
            if (node.is_decl) {
                // TODO: forbid redeclaration
                MyType type = GetType(node.val, symbol_table);
                AllocaInst* alloca =
                    builder->CreateAlloca(TypeToLlvm(type), nullptr, node.id);
                symbol_table.AddSymbol(node.id, alloca);
            }
            AllocaInst* alloca = symbol_table.GetSymbol(node.id);
            Value* val = Codegen(node.val);
            builder->CreateStore(val, alloca);
            return nullptr;
        },

        [this](const IdNode& node) -> Value* {
            AllocaInst* alloca = symbol_table.GetSymbol(node.id);
            return builder->CreateLoad(alloca->getAllocatedType(), alloca,
                                       node.id);
        },

        [this](const ConstantNode& node) -> Value* {
            Value* val = ConstantInt::get(*ctx, APInt(32, node.value));
            return val;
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
                types::MyFunctionType myfun_type =
                    symbol_table.GetFunction(node.fun_name);
                FunctionType* fun_type = FunctionTypeToLlvm(myfun_type);
                if (!fun_type) {
                    throw SemanticError("Undeclared function {}",
                                        node.fun_name);
                }
                fun = DeclareFunction(node.fun_name, fun_type);
                assert(fun);
            }

            // TODO: handle incorrect signature
            return builder->CreateCall(fun, args);
        },

        [this](const FunNode& node) -> Value* {
            auto fun_name = node.IsAnonymous() ? kAnonFunName : node.fun_name;
            if (separate_modules) {
                NewModule(fun_name);
            }

            Function* fun;
            if (node.IsAnonymous()) {
                Type* ret_type =
                    TypeToLlvm(types::GetType(node.body->ret, symbol_table));
                FunctionType* fun_type = FunctionType::get(ret_type, {}, false);
                fun = Function::Create(fun_type, Function::ExternalLinkage,
                                       fun_name, module.get());
                BasicBlock* BB = BasicBlock::Create(*ctx, "entry", fun);
                builder->SetInsertPoint(BB);
                Codegen(node.body);
            } else {
                FunctionType* fun_type = FunctionTypeToLlvm(node.type);
                fun = Function::Create(fun_type, Function::ExternalLinkage,
                                       fun_name, module.get());
                auto arg_iter = fun->args().begin();
                for (const auto& name : node.arg_names) {
                    arg_iter->setName(name);
                    ++arg_iter;
                }

                BasicBlock* BB = BasicBlock::Create(*ctx, "entry", fun);
                builder->SetInsertPoint(BB);

                symbol_table.EnterScope();
                for (auto& arg : fun->args()) {
                    auto arg_name = arg.getName();
                    AllocaInst* alloca = CreateEntryBlockAlloca(fun, arg_name);
                    symbol_table.AddSymbol(std::string(arg_name), alloca);
                    builder->CreateStore(&arg, alloca);
                }

                assert(node.body);
                Codegen(node.body);

                symbol_table.ExitScope();
                symbol_table.AddFunction(node.fun_name, node.type);
            }

            verifyFunction(*fun, &errs());

            if (separate_modules) {
                CompileModule(node.IsAnonymous());
            }

            return nullptr;
        },

        [this](const IfElseNode& node) -> Value* {
            Value* cond_val = Codegen(node.cond);
            Function* fun = builder->GetInsertBlock()->getParent();

            BasicBlock* then_bb = BasicBlock::Create(*ctx, "then", fun);
            BasicBlock* else_bb = BasicBlock::Create(*ctx, "else");
            BasicBlock* cont_bb = BasicBlock::Create(*ctx, "ifcont");

            builder->CreateCondBr(cond_val, then_bb, else_bb);

            builder->SetInsertPoint(then_bb);
            Codegen(node.then_block);
            builder->CreateBr(cont_bb);
            then_bb = builder->GetInsertBlock();

            fun->insert(fun->end(), else_bb);
            builder->SetInsertPoint(else_bb);
            Codegen(node.else_block);
            builder->CreateBr(cont_bb);
            else_bb = builder->GetInsertBlock();

            fun->insert(fun->end(), cont_bb);
            builder->SetInsertPoint(cont_bb);

            return nullptr;
        }};
    return std::visit(visitor, node->GetVariant());
}

void LlvmJitCompiler::NewModule(std::string name) {
    ctx = std::make_unique<LLVMContext>();
    module = std::make_unique<Module>(name, *ctx);
    builder = std::make_unique<IRBuilder<>>(*ctx);

    ImportStandardFunctions();

    if (name == kAnonFunName) {
        // Remove the previous anonymous function
        cantFail(resource_tracker->remove());
        resource_tracker = jit->getMainJITDylib().createResourceTracker();
    }
}

void LlvmJitCompiler::CompileModule(bool anon) {
    auto ts_module = orc::ThreadSafeModule(std::move(module), std::move(ctx));
    if (auto err =
            anon ? jit->addIRModule(resource_tracker, std::move(ts_module))
                 : jit->addIRModule(std::move(ts_module))) {
        throw SemanticError("Failed to add module to LLJIT:\n{}",
                            toString(std::move(err)));
    }
}

void ReplShell::EvaluateAndPrint(Ptr<FunNode> node) {
    Value* val = Codegen(node);

    // If the top-level statement is an expression, we compile it as an
    // anonymous function, and then evaluate it:
    if (node->IsAnonymous()) {
        Type* type = val->getType();
        auto fun = jit->lookup(kAnonFunName);
        assert(fun);
        if (type->isVoidTy()) {
            auto fun_ptr = fun->toPtr<void (*)()>();
            fun_ptr();
        } else if (type->isIntegerTy()) {
            auto fun_ptr = fun->toPtr<int (*)()>();
            auto result = fun_ptr();
            out << result << "\n";
        } else {
            out << type->getTypeID() << "\n";
            assert(false);
        }
    }
}

void IrGenerator::Compile(Ptr<FunNode> node) {
    if (node->IsAnonymous()) {
        throw SemanticError(
            "Anonymous expressions not permitted in IR generation mode");
    }
    Codegen(node);
    if (err) {
        throw SemanticError("Couldn't write to file:\n{}", err.message());
    }
}

void IrGenerator::Spew() { module->print(out, nullptr); }

}  // namespace codegen

}  // namespace mylang
