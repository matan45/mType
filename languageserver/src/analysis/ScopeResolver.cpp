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
#include <utility>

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
    }

    class ScopeResolver::Collector
    {
    public:
        explicit Collector(std::shared_ptr<environment::Environment> env) : env_(std::move(env)) {}

        const CompletionScope& at(const std::vector<const ast::ASTNode*>& path)
        {
            const std::size_t steps = path.empty() ? 0 : path.size() - 1;
            std::size_t same = 0;
            while (same < std::min(steps, steps_.size()) && steps_[same].node == path[same] &&
                   steps_[same].child == path[same + 1]) {
                ++same;
            }
            // Another child of a node on the last path: go on from the last one.
            const bool sameNode = same < std::min(steps, steps_.size()) && steps_[same].node == path[same];
            leaveTo(sameNode ? same + 1 : same);
            if (sameNode && goOn(steps_[same], path[same + 1])) {
                ++same;
            } else {
                leaveTo(same);
            }
            for (; same < steps; ++same) enter(path[same], path[same + 1]);
            return scope_;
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

    private:
        // One node of the path, with what to put back when the path leaves it.
        struct Step
        {
            const ast::ASTNode* node = nullptr;
            const ast::ASTNode* child = nullptr;
            std::size_t statementsRead = 0;   // of a list of statements or cases
            std::size_t bindingsKept = 0;     // the scope before the node, but for `hidden`
            std::vector<ScopeBinding> hidden; // locals around a class or callable
            const ast::nodes::classes::ClassNode* enclosingClass = nullptr;
            const ast::ASTNode* enclosingCallable = nullptr;
            bool insideLambda = false;
        };

        void enter(const ast::ASTNode* node, const ast::ASTNode* child)
        {
            Step step;
            step.node = node;
            step.child = child;
            step.bindingsKept = scope_.bindings().size();
            step.enclosingClass = scope_.enclosingClass;
            step.enclosingCallable = scope_.enclosingCallable;
            step.insideLambda = insideLambda_;
            steps_.push_back(std::move(step));
            declareFor(node, child);
        }

        void leaveTo(std::size_t count)
        {
            while (steps_.size() > count) {
                Step& step = steps_.back();
                scope_.removeFrom(step.bindingsKept);
                for (auto& binding : step.hidden) scope_.add(std::move(binding));
                scope_.enclosingClass = step.enclosingClass;
                scope_.enclosingCallable = step.enclosingCallable;
                insideLambda_ = step.insideLambda;
                steps_.pop_back();
            }
        }

        // Declares what stands between the statement or case the step was at
        // and `child`; false when `child` is no later one of the same list.
        bool goOn(Step& step, const ast::ASTNode* child)
        {
            const auto* cases = casesOf(step.node);
            const Statements* list = cases ? cases : statementsOf(step.node, child);
            if (!list || !contains(*list, child, step.statementsRead)) return false;
            step.child = child;
            step.statementsRead = cases ? casesBefore(*cases, child, step.statementsRead)
                                        : statementsBefore(*list, child, isProgram(step.node), step.statementsRead);
            return true;
        }

        void declareFor(const ast::ASTNode* node, const ast::ASTNode* child)
        {
            if (enterContainer(node, child)) return;
            if (enterDeclarationScope(node, child)) return;
            enterBoundary(node);
        }

        static bool isProgram(const ast::ASTNode* node)
        {
            return dynamic_cast<const ast::nodes::statements::ProgramNode*>(node) != nullptr;
        }

        static bool contains(const Statements& statements, const ast::ASTNode* child, std::size_t from)
        {
            return std::any_of(statements.begin() + static_cast<std::ptrdiff_t>(from), statements.end(),
                               [child](const auto& statement) { return statement.get() == child; });
        }

        // The list `child` is a statement of, or null.
        static const Statements* statementsOf(const ast::ASTNode* node, const ast::ASTNode* child)
        {
            namespace st = ast::nodes::statements;
            if (auto* p = dynamic_cast<const st::ProgramNode*>(node)) return &p->getStatements();
            if (auto* b = dynamic_cast<const st::BlockNode*>(node)) return &b->getStatements();
            if (auto* d = dynamic_cast<const st::DefaultCaseNode*>(node)) return &d->getStatements();
            auto* c = dynamic_cast<const st::CaseNode*>(node);
            return c && c->getValue() != child ? &c->getStatements() : nullptr;
        }

        static const Statements* casesOf(const ast::ASTNode* node)
        {
            auto* s = dynamic_cast<const ast::nodes::statements::SwitchNode*>(node);
            return s ? &s->getCases() : nullptr;
        }

        // Program, Block, Switch, Case / Default: declarations before the child.
        bool enterContainer(const ast::ASTNode* node, const ast::ASTNode* child)
        {
            if (const Statements* statements = statementsOf(node, child)) {
                steps_.back().statementsRead = statementsBefore(*statements, child, isProgram(node), 0);
            } else if (const Statements* cases = casesOf(node)) {
                // The child may be the switch expression itself, before all cases.
                if (contains(*cases, child, 0)) steps_.back().statementsRead = casesBefore(*cases, child, 0);
            } else {
                return dynamic_cast<const ast::nodes::statements::CaseNode*>(node) != nullptr;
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
                hideLocals();
                scope_.enclosingClass = cls;
            } else if (isCallable(node)) {
                hideLocals();
                insideLambda_ = false;
                scope_.enclosingCallable = node;
                for (auto& [name, type] : callableParameters(*node)) {
                    add({name, BindingKind::Parameter, std::move(type), false, false, node, nullptr});
                }
            }
        }

        // All switch cases share one scope (ControlFlowCompiler::compileSwitch):
        // inside case k, every statement of cases 0..k-1 is visible. Declares
        // those of the cases from `from` up to `child` and returns where that is.
        std::size_t casesBefore(const Statements& cases, const ast::ASTNode* child, std::size_t from)
        {
            namespace st = ast::nodes::statements;
            for (; from < cases.size() && cases[from].get() != child; ++from) {
                if (auto* c = dynamic_cast<const st::CaseNode*>(cases[from].get())) {
                    statementsBefore(c->getStatements(), nullptr, false, 0);
                } else if (auto* d = dynamic_cast<const st::DefaultCaseNode*>(cases[from].get())) {
                    statementsBefore(d->getStatements(), nullptr, false, 0);
                }
            }
            return from;
        }

        // Declares the statements from `from` up to `child` and returns where
        // that is, or their number.
        std::size_t statementsBefore(const Statements& statements, const ast::ASTNode* child, bool global,
                                     std::size_t from)
        {
            for (; from < statements.size() && statements[from].get() != child; ++from) {
                auto* assignment = dynamic_cast<const AssignmentNode*>(statements[from].get());
                if (!assignment) continue;
                if (assignment->getVariableType() != value::ValueType::VOID) {
                    declare(*assignment, BindingKind::Local, global);
                } else if (!global && declaresUntyped(*assignment)) {
                    // Through only the bindings before it, as the compiler
                    // compiles a right-hand side before its target.
                    add({assignment->getVariableName(), BindingKind::Local,
                         typeOfInitializer(assignment->getValue()), false, false, assignment,
                         assignment->getValue()});
                }
            }
            return from;
        }

        void declare(const AssignmentNode& assignment, BindingKind kind, bool global)
        {
            add({assignment.getVariableName(), kind, declaredTypeOf(assignment),
                 assignment.isNullableType(), global, &assignment, nullptr});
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
            if (!binding.name.empty()) scope_.add(std::move(binding));
        }

        // Until the path leaves the node. The globals are the program's, so
        // they come before every local.
        void hideLocals()
        {
            const auto& bindings = scope_.bindings();
            const auto locals = std::partition_point(bindings.begin(), bindings.end(),
                                                     [](const ScopeBinding& b) { return b.global; });
            Step& step = steps_.back();
            step.bindingsKept = static_cast<std::size_t>(locals - bindings.begin());
            step.hidden = scope_.removeFrom(step.bindingsKept);
        }

        ::types::UnifiedTypePtr typeOfInitializer(const ast::ASTNode* value) const
        {
            if (auto literal = literalTypeOf(value)) return literal;
            if (auto* cast = dynamic_cast<const ast::nodes::expressions::CastExpression*>(value)) {
                return unifiedTypeOf(cast->getTargetType());
            }
            const ReceiverTypeResolver resolver(env_, nullptr, 0, 0, &scope_);
            return resolver.resolve(value);
        }

        std::shared_ptr<environment::Environment> env_;
        CompletionScope scope_;
        std::vector<Step> steps_;  // of the last path
        bool insideLambda_ = false;
    };

    ScopeResolver::ScopeResolver(std::shared_ptr<environment::Environment> env)
        : collector_(std::make_unique<Collector>(std::move(env)))
    {
    }

    ScopeResolver::~ScopeResolver() = default;

    const CompletionScope& ScopeResolver::at(const std::vector<const ast::ASTNode*>& path)
    {
        return collector_->at(path);
    }

    bool ScopeResolver::declares(const AssignmentNode& assignment) const
    {
        return collector_->declaresUntyped(assignment);
    }

    CompletionScope resolveScope(const std::vector<const ast::ASTNode*>& path,
                                 const std::shared_ptr<environment::Environment>& env)
    {
        return ScopeResolver(env).at(path);
    }
}
