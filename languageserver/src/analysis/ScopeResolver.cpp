#include "ScopeResolver.hpp"

#include "DeclaredTypes.hpp"
#include "ReceiverTypeResolver.hpp"
#include "TypeHierarchy.hpp"
#include "TypeNames.hpp"

#include "../../../mType/ast/ASTNode.hpp"
#include "../../../mType/ast/GenericType.hpp"
#include "../../../mType/ast/nodes/classes/ClassNode.hpp"
#include "../../../mType/ast/nodes/classes/ConstructorNode.hpp"
#include "../../../mType/ast/nodes/classes/FieldNode.hpp"
#include "../../../mType/ast/nodes/classes/MethodNode.hpp"
#include "../../../mType/ast/nodes/expressions/BinaryExpNode.hpp"
#include "../../../mType/ast/nodes/expressions/CastExpression.hpp"
#include "../../../mType/ast/nodes/expressions/LambdaNode.hpp"
#include "../../../mType/ast/nodes/expressions/VariableNode.hpp"
#include "../../../mType/ast/nodes/functions/FunctionNode.hpp"
#include "../../../mType/ast/nodes/statements/AssignmentNode.hpp"
#include "../../../mType/ast/nodes/statements/BlockNode.hpp"
#include "../../../mType/ast/nodes/statements/CaseNode.hpp"
#include "../../../mType/ast/nodes/statements/CatchNode.hpp"
#include "../../../mType/ast/nodes/statements/DefaultCaseNode.hpp"
#include "../../../mType/ast/nodes/statements/ForEachNode.hpp"
#include "../../../mType/ast/nodes/statements/ForNode.hpp"
#include "../../../mType/ast/nodes/statements/MatchCaseNode.hpp"
#include "../../../mType/ast/nodes/statements/ProgramNode.hpp"
#include "../../../mType/ast/nodes/statements/SwitchNode.hpp"

#include <algorithm>

namespace mtype::lsp::analysis
{
    namespace
    {
        using Statements = std::vector<std::unique_ptr<ast::ASTNode>>;
        using ast::nodes::statements::AssignmentNode;

        bool isCallable(const ast::ASTNode* node)
        {
            return dynamic_cast<const ast::nodes::functions::FunctionNode*>(node)
                || dynamic_cast<const ast::nodes::classes::MethodNode*>(node)
                || dynamic_cast<const ast::nodes::classes::ConstructorNode*>(node);
        }

        // `x = x op ...` — how the parser spells `x += 1` (and an explicit
        // `x = x + 1`): a write to an existing `x`, never a declaration.
        bool readsItself(const AssignmentNode& assignment)
        {
            auto* binary = dynamic_cast<const ast::nodes::expressions::BinaryExpNode*>(assignment.getValue());
            if (!binary) return false;
            auto* left = dynamic_cast<const ast::nodes::expressions::VariableNode*>(binary->getLeft());
            return left && left->getName() == assignment.getVariableName();
        }

        class ScopeCollector
        {
        public:
            explicit ScopeCollector(const std::shared_ptr<environment::Environment>& env) : env_(env) {}

            CompletionScope collect(const std::vector<const ast::ASTNode*>& path)
            {
                for (std::size_t i = 0; i + 1 < path.size(); ++i) {
                    enter(path[i], path[i + 1]);
                }
                inferUntypedBindings();
                return std::move(scope_);
            }

        private:
            void enter(const ast::ASTNode* node, const ast::ASTNode* child)
            {
                if (enterContainer(node, child)) return;
                if (enterDeclarationScope(node, child)) return;
                enterBoundary(node);
            }

            // Program, Block, Switch, Case / Default: declarations before the child.
            bool enterContainer(const ast::ASTNode* node, const ast::ASTNode* child)
            {
                namespace st = ast::nodes::statements;
                if (auto* p = dynamic_cast<const st::ProgramNode*>(node)) {
                    statementsBefore(p->getStatements(), child, /*global=*/true);
                } else if (auto* b = dynamic_cast<const st::BlockNode*>(node)) {
                    statementsBefore(b->getStatements(), child, false);
                } else if (auto* s = dynamic_cast<const st::SwitchNode*>(node)) {
                    casesBefore(s->getCases(), child);
                } else if (auto* c = dynamic_cast<const st::CaseNode*>(node)) {
                    if (c->getValue() != child) statementsBefore(c->getStatements(), child, false);
                } else if (auto* d = dynamic_cast<const st::DefaultCaseNode*>(node)) {
                    statementsBefore(d->getStatements(), child, false);
                } else {
                    return false;
                }
                return true;
            }

            // For / ForEach / Catch / MatchCase / Lambda: the binding they introduce.
            bool enterDeclarationScope(const ast::ASTNode* node, const ast::ASTNode* child)
            {
                namespace st = ast::nodes::statements;
                if (auto* f = dynamic_cast<const st::ForNode*>(node)) {
                    auto* init = dynamic_cast<const AssignmentNode*>(f->getInitialization());
                    if (init && init != child) declare(*init, BindingKind::LoopVariable, false);
                } else if (auto* fe = dynamic_cast<const st::ForEachNode*>(node)) {
                    if (fe->getBody() == child) {
                        add({fe->getVariableName(), BindingKind::LoopVariable, declaredTypeOf(*fe),
                             fe->getVariableTypeInfo().isNullable, false, fe, nullptr});
                    }
                } else if (auto* c = dynamic_cast<const st::CatchNode*>(node)) {
                    add({c->getVariableName(), BindingKind::CatchVariable,
                         unifiedTypeFromTypeName(c->getExceptionType()), false, false, c, nullptr});
                } else if (auto* m = dynamic_cast<const st::MatchCaseNode*>(node)) {
                    if (m->getPatternKind() == st::PatternKind::TYPE && m->getBody() == child) {
                        add({m->getBindingName(), BindingKind::PatternVariable,
                             unifiedTypeFromTypeName(m->getTypeName()), false, false, m, nullptr});
                    }
                } else if (auto* l = dynamic_cast<const ast::nodes::expressions::LambdaNode*>(node)) {
                    insideLambda_ = true;
                    for (const auto& param : l->getParameters()) {
                        add({param.name, BindingKind::LambdaParameter, unifiedTypeOf(param.type.get()),
                             false, false, l, nullptr});
                    }
                } else {
                    return false;
                }
                return true;
            }

            // Class and callable bodies don't see the locals around them.
            void enterBoundary(const ast::ASTNode* node)
            {
                if (auto* cls = dynamic_cast<const ast::nodes::classes::ClassNode*>(node)) {
                    dropLocals();
                    scope_.enclosingClass = cls;
                } else if (isCallable(node)) {
                    dropLocals();
                    insideLambda_ = false;
                    scope_.enclosingCallable = node;
                    for (auto& [name, type] : callableParameters(*node)) {
                        add({name, BindingKind::Parameter, std::move(type), false, false, node, nullptr});
                    }
                }
            }

            // All switch cases share one scope (ControlFlowCompiler::compileSwitch):
            // inside case k, every statement of cases 0..k-1 is visible. Nothing
            // when the child is the switch expression itself.
            void casesBefore(const Statements& cases, const ast::ASTNode* child)
            {
                namespace st = ast::nodes::statements;
                const auto at = std::find_if(cases.begin(), cases.end(),
                                             [child](const auto& c) { return c.get() == child; });
                for (auto it = cases.begin(); it != at && at != cases.end(); ++it) {
                    if (auto* c = dynamic_cast<const st::CaseNode*>(it->get())) {
                        statementsBefore(c->getStatements(), nullptr, false);
                    } else if (auto* d = dynamic_cast<const st::DefaultCaseNode*>(it->get())) {
                        statementsBefore(d->getStatements(), nullptr, false);
                    }
                }
            }

            void statementsBefore(const Statements& statements, const ast::ASTNode* child, bool global)
            {
                for (const auto& statement : statements) {
                    if (statement.get() == child) return;
                    auto* assignment = dynamic_cast<const AssignmentNode*>(statement.get());
                    if (!assignment) continue;
                    if (assignment->getVariableType() != value::ValueType::VOID) {
                        declare(*assignment, BindingKind::Local, global);
                    } else if (!global && declaresUntyped(*assignment)) {
                        add({assignment->getVariableName(), BindingKind::Local, nullptr, false, false,
                             assignment, assignment->getValue()});
                    }
                }
            }

            void declare(const AssignmentNode& assignment, BindingKind kind, bool global)
            {
                add({assignment.getVariableName(), kind, declaredTypeOf(assignment),
                     assignment.isNullableType(), global, &assignment, nullptr});
            }

            // StatementCompiler_VarStorage emitVariableReassignment: a new
            // type-inferred local only in a real function frame (a callable or
            // a lambda) for a name that is no local, global or field.
            bool declaresUntyped(const AssignmentNode& assignment) const
            {
                const auto& name = assignment.getVariableName();
                if (!scope_.enclosingCallable && !insideLambda_) return false;
                if (name.empty() || scope_.find(name) || readsItself(assignment)) return false;
                return !isFieldOfEnclosingClass(name);
            }

            bool isFieldOfEnclosingClass(const std::string& name) const
            {
                const auto* cls = scope_.enclosingClass;
                if (!cls) return false;
                for (const auto& field : cls->getFields()) {
                    auto* f = dynamic_cast<const ast::nodes::classes::FieldNode*>(field.get());
                    if (f && f->getName() == name) return true;
                }
                if (!env_ || !cls->hasParentClass()) return false;
                const TypeHierarchy hierarchy(*env_);
                const auto& parent = cls->getParentClassName();
                return hierarchy.fieldNamed(parent, name, MemberScope::Instance).has_value()
                    || hierarchy.fieldNamed(parent, name, MemberScope::Static).has_value();
            }

            void add(ScopeBinding binding)
            {
                if (!binding.name.empty()) scope_.bindings.push_back(std::move(binding));
            }

            void dropLocals()
            {
                auto& bindings = scope_.bindings;
                bindings.erase(std::remove_if(bindings.begin(), bindings.end(),
                                              [](const ScopeBinding& b) { return !b.global; }),
                               bindings.end());
            }

            // In declaration order, each through only the bindings before it,
            // as the compiler compiles a right-hand side before its target.
            void inferUntypedBindings()
            {
                auto& bindings = scope_.bindings;
                for (std::size_t i = 0; i < bindings.size(); ++i) {
                    if (bindings[i].type || !bindings[i].initializer) continue;
                    CompletionScope before;
                    before.bindings.assign(bindings.begin(), bindings.begin() + static_cast<std::ptrdiff_t>(i));
                    before.enclosingClass = scope_.enclosingClass;
                    before.enclosingCallable = scope_.enclosingCallable;
                    bindings[i].type = typeOfInitializer(*bindings[i].initializer, before);
                }
            }

            ::types::UnifiedTypePtr typeOfInitializer(const ast::ASTNode& value, const CompletionScope& before) const
            {
                if (auto literal = literalTypeOf(&value)) return literal;
                if (auto* cast = dynamic_cast<const ast::nodes::expressions::CastExpression*>(&value)) {
                    return unifiedTypeOf(cast->getTargetType());
                }
                const ReceiverTypeResolver resolver(env_, nullptr, 0, 0, &before);
                return resolver.resolve(&value);
            }

            std::shared_ptr<environment::Environment> env_;
            CompletionScope scope_;
            bool insideLambda_ = false;
        };
    }

    CompletionScope resolveScope(const std::vector<const ast::ASTNode*>& path,
                                 const std::shared_ptr<environment::Environment>& env)
    {
        return ScopeCollector(env).collect(path);
    }
}
