#include "codegen.hpp"

#include <llvm/IR/IRBuilder.h>
#include <llvm/IR/Instructions.h>

#include "mylang/ast.hpp"
#include "mylang/error.hpp"
#include "mylang/types.hpp"
#include "type_visitor.hpp"
#include "util/overloads.hpp"

namespace mylang {

using namespace llvm;
using types::GetType;
using types::MyType;

llvm::Value* CodeGenerator::Generate(Ptr<ast::INode> node) {
    const auto visitor = overloads{
        [this](const ast::BlockNode& node) -> Value* {
            for (auto stmt : node.stmts) {
                Generate(stmt);
            }
            if (node.ret && GetType(node.ret, symbol_table) == MyType::kVoid) {
                builder->CreateRetVoid();
            } else if (node.ret) {
                builder->CreateRet(Generate(node.ret));
            }
            return nullptr;
        },

        [](const ast::ExpressionListNode&) -> Value* { return nullptr; },

        [this](const ast::BinaryOperationNode& node) -> Value* {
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

            Value* lhs = Generate(node.lhs);
            Value* rhs = Generate(node.rhs);

            switch (node.oper) {
                case '+':
                    // check_types(types::MyType::kInt);
                    return builder->CreateAdd(lhs, rhs, "addtmp");
                case '*':
                    // check_types(types::MyType::kInt);
                    return builder->CreateMul(lhs, rhs, "multmp");
                case '-':
                    // check_types(types::MyType::kInt);
                    return builder->CreateSub(lhs, rhs, "subtmp");
                case '/':
                    // check_types(types::MyType::kInt);
                    return builder->CreateSDiv(lhs, rhs, "divtmp");
                default:
                    throw SemanticError("Invalid operator {}", node.oper);
            }
        },

        [this](const ast::AssignmentNode& node) -> Value* {
            if (node.is_decl) {
                if (symbol_table.GetSymbol(node.id) != nullptr) {
                    throw SemanticError("Redefinition of {}", node.id);
                }
                MyType type = GetType(node.val, symbol_table);
                AllocaInst* alloca = builder->CreateAlloca(
                    types::TypeToLlvm(ctx.get(), type), nullptr, node.id);
                symbol_table.AddSymbol(node.id, alloca);
            }
            Value* alloca = symbol_table.GetSymbol(node.id);
            if (!alloca) {
                throw SemanticError("Undefined reference to {}", node.id);
            }
            Value* val = Generate(node.val);
            builder->CreateStore(val, alloca);
            return nullptr;
        },

        [this](const ast::IdNode& node) -> Value* {
            AllocaInst* alloca = symbol_table.GetSymbol(node.id);
            if (!alloca) {
                throw SemanticError("Undefined reference to {}", node.id);
            }
            return builder->CreateLoad(alloca->getAllocatedType(), alloca,
                                       node.id);
        },

        [this](const ast::ConstantNode& node) -> Value* {
            return ConstantInt::get(*ctx, APInt(32, node.value));
        },

        [this](const ast::CallNode& node) -> Value* {
            std::vector<Value*> args;
            auto arg = node.args;
            while (arg) {
                args.push_back(Generate(arg->first));
                arg = arg->next;
            }

            Function* fun = module->getFunction(node.fun_name);
            if (!fun) {
                types::MyFunctionType myfun_type =
                    symbol_table.GetFunction(node.fun_name);
                FunctionType* fun_type =
                    types::FunctionTypeToLlvm(ctx.get(), myfun_type);
                if (!fun_type) {
                    throw SemanticError("Undeclared function {}",
                                        node.fun_name);
                }
                fun = Function::Create(fun_type, Function::ExternalLinkage,
                                       node.fun_name, module.get());
                assert(fun);
            }

            // TODO: handle incorrect signature
            return builder->CreateCall(fun, args);
        },

        [this](const ast::FunNode& node) -> Value* {
            assert(!node.IsAnonymous());
            auto fun_name = node.fun_name;

            auto fun_type = types::FunctionTypeToLlvm(ctx.get(), node.type);
            auto fun = Function::Create(fun_type, Function::ExternalLinkage,
                                        fun_name, module.get());

            BasicBlock* BB = BasicBlock::Create(*ctx, "entry", fun);
            builder->SetInsertPoint(BB);
            symbol_table.EnterScope();

            auto arg_iter = fun->args().begin();
            for (const auto& name : node.arg_names) {
                arg_iter->setName(name);
                // TODO: proper typing
                AllocaInst* alloca = builder->CreateAlloca(
                    types::TypeToLlvm(ctx.get(), MyType::kInt), nullptr, name);
                builder->CreateStore(arg_iter, alloca);
                symbol_table.AddSymbol(name, alloca);
                ++arg_iter;
            }

            Generate(node.body);

            if (!node.body->ret) {
                if (node.type.return_type == types::MyType::kVoid) {
                    builder->CreateRetVoid();
                } else {
                    throw SemanticError("Function {} doesn't return anything",
                                        node.fun_name);
                }
            }

            symbol_table.ExitScope();
            symbol_table.AddFunction(node.fun_name, node.type);

            return nullptr;
        },

        [this](const ast::IfElseNode& node) -> Value* {
            Value* cond_val_int = Generate(node.cond);
            Value* cond_val =
                builder->CreateICmpNE(cond_val_int, builder->getInt32(0));
            Function* fun = builder->GetInsertBlock()->getParent();

            BasicBlock* then_bb = BasicBlock::Create(*ctx, "then", fun);
            BasicBlock* else_bb = BasicBlock::Create(*ctx, "else");
            BasicBlock* cont_bb = BasicBlock::Create(*ctx, "ifcont");

            builder->CreateCondBr(cond_val, then_bb, else_bb);

            builder->SetInsertPoint(then_bb);
            Generate(node.then_block);
            builder->CreateBr(cont_bb);

            fun->insert(fun->end(), else_bb);
            builder->SetInsertPoint(else_bb);
            Generate(node.else_block);
            builder->CreateBr(cont_bb);

            fun->insert(fun->end(), cont_bb);
            builder->SetInsertPoint(cont_bb);

            return nullptr;
        }};
    return std::visit(visitor, node->GetVariant());
}

}  // namespace mylang