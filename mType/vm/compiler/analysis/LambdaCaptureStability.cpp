#include "LambdaCaptureStability.hpp"

#include <cstddef>
#include <deque>
#include <unordered_map>
#include <vector>
#include "../../../ast/utils/AstChildren.hpp"
#include "../../../ast/ASTNode.hpp"
#include "../../../ast/nodes/classes/ConstructorNode.hpp"
#include "../../../ast/nodes/classes/FieldNode.hpp"
#include "../../../ast/nodes/classes/MemberAccessNode.hpp"
#include "../../../ast/nodes/classes/MethodCallNode.hpp"
#include "../../../ast/nodes/classes/MethodNode.hpp"
#include "../../../ast/nodes/expressions/LambdaNode.hpp"
#include "../../../ast/nodes/expressions/UnaryExpNode.hpp"
#include "../../../ast/nodes/expressions/VariableNode.hpp"
#include "../../../ast/nodes/functions/FunctionNode.hpp"
#include "../../../ast/nodes/statements/AssignmentNode.hpp"
#include "../../../ast/nodes/statements/BlockNode.hpp"
#include "../../../ast/nodes/statements/CatchNode.hpp"
#include "../../../ast/nodes/statements/DoWhileNode.hpp"
#include "../../../ast/nodes/statements/ForEachNode.hpp"
#include "../../../ast/nodes/statements/ForNode.hpp"
#include "../../../ast/nodes/statements/MemberAssignmentNode.hpp"
#include "../../../ast/nodes/statements/SwitchNode.hpp"
#include "../../../ast/nodes/statements/WhileNode.hpp"
#include "../../../token/TokenType.hpp"
#include "../../../value/ValueType.hpp"

namespace vm::compiler::analysis
{
    namespace
    {
        using namespace ast;

        bool isLoop(ASTNode* node)
        {
            return dynamic_cast<WhileNode*>(node) || dynamic_cast<DoWhileNode*>(node) ||
                   dynamic_cast<ForNode*>(node) || dynamic_cast<ForEachNode*>(node);
        }

        // Code that runs whenever it is called, not where it is written.
        bool isCallable(ASTNode* node)
        {
            return dynamic_cast<LambdaNode*>(node) || dynamic_cast<FunctionNode*>(node) ||
                   dynamic_cast<MethodNode*>(node) || dynamic_cast<ConstructorNode*>(node) ||
                   dynamic_cast<FieldNode*>(node);
        }

        bool opensScope(ASTNode* node)
        {
            return dynamic_cast<BlockNode*>(node) || dynamic_cast<ForNode*>(node) ||
                   dynamic_cast<ForEachNode*>(node) || dynamic_cast<CatchNode*>(node) ||
                   dynamic_cast<SwitchNode*>(node) || isCallable(node);
        }

        // The variable a member path starts at: `p` for `p.x` and `p.a.b`.
        std::string rootVariable(ASTNode* object)
        {
            while (auto* member = dynamic_cast<MemberAccessNode*>(object))
            {
                object = member->getObject();
            }
            auto* variable = dynamic_cast<VariableNode*>(object);
            return variable ? variable->getName() : "";
        }

        // The fields a member path goes through, outermost first: {a, b} for
        // `p.a.b`.
        std::vector<std::string> fieldPath(ASTNode* object)
        {
            std::vector<std::string> path;
            while (auto* member = dynamic_cast<MemberAccessNode*>(object))
            {
                path.insert(path.begin(), member->getMemberName());
                object = member->getObject();
            }
            return path;
        }

        // The nodes from `body` down to `lambda`, the lambda excluded; empty
        // when the lambda is not under `body` or a node kind is unknown.
        struct AncestorFinder
        {
            const ASTNode* lambda;
            std::vector<const ASTNode*> open;
            std::unordered_set<const ASTNode*> ancestors;
            bool found = false;
            bool unknownNode = false;

            void walk(ASTNode* node)
            {
                if (!node || found || unknownNode)
                {
                    return;
                }
                if (node == lambda)
                {
                    found = true;
                    ancestors.insert(open.begin(), open.end());
                    return;
                }
                open.push_back(node);
                if (!ast::utils::AstChildren::forEach(node, [this](ASTNode* child) { walk(child); }))
                {
                    unknownNode = true;
                }
                open.pop_back();
            }
        };

        struct Binding
        {
            size_t declSeq = 0;             // walk position of the declaration; 0 outside the body
            const ASTNode* loop = nullptr;  // innermost loop of the declaring callable around it
            bool storedAfterCapture = false;
            bool usedByLambda = false;
        };

        struct OpenLoop
        {
            const ASTNode* node;
            size_t entrySeq;
        };

        // One walk in execution order that matches every store and read to the
        // binding it names (see the header).
        class BindingWalker
        {
        public:
            BindingWalker(const ASTNode* lambda, const std::unordered_set<const ASTNode*>& ancestors,
                          const LambdaCaptureStability::ValueClassVariable& isValueClassVariable,
                          const LambdaCaptureStability::ValueClassCall& changesValueClassVariable)
                : lambda(lambda), ancestors(ancestors), isValueClassVariable(isValueClassVariable),
                  changesValueClassVariable(changesValueClassVariable)
            {
                scopes.emplace_back();
                loops.emplace_back();
            }

            bool unknownNode = false;

            void walk(ASTNode* node)
            {
                if (!node || unknownNode)
                {
                    return;
                }
                const size_t entry = ++seq;
                const bool isLambda = node == lambda;
                if (isLambda)
                {
                    enterLambda(entry);
                }
                const bool callable = isCallable(node);
                const bool loop = isLoop(node);
                const bool scope = opensScope(node);
                if (scope) scopes.emplace_back();
                if (callable)
                {
                    callables.push_back(entry);
                    loops.emplace_back();
                    declareParameters(node);
                }
                if (loop) loops.back().push_back({node, entry});
                declareOnEntry(node);
                walkChildren(node);
                onExit(node);
                if (loop) loops.back().pop_back();
                if (callable)
                {
                    loops.pop_back();
                    callables.pop_back();
                }
                if (scope) scopes.pop_back();
                if (isLambda) insideLambda = false;
            }

            CaptureStability result() const
            {
                CaptureStability out;
                auto visible = visibleAtLambda;
                for (const auto& [name, binding] : outerBindings)
                {
                    visible.emplace(name, binding);  // unless a local shadows it
                }
                for (const auto& [name, binding] : visible)
                {
                    classify(name, *binding, out);
                }
                return out;
            }

        private:
            const ASTNode* lambda;
            const std::unordered_set<const ASTNode*>& ancestors;
            const LambdaCaptureStability::ValueClassVariable& isValueClassVariable;
            const LambdaCaptureStability::ValueClassCall& changesValueClassVariable;
            std::deque<Binding> bindings;
            std::vector<std::unordered_map<std::string, Binding*>> scopes;
            std::vector<std::vector<OpenLoop>> loops;  // per open callable; [0] is the body
            std::vector<size_t> callables;             // entry positions of open callables
            std::unordered_map<std::string, Binding*> outerBindings;
            std::unordered_map<std::string, Binding*> visibleAtLambda;
            size_t seq = 0;
            size_t lambdaEntry = 0;
            bool reachedLambda = false;
            bool insideLambda = false;

            void enterLambda(size_t entry)
            {
                reachedLambda = true;
                insideLambda = true;
                lambdaEntry = entry;
                for (const auto& scope : scopes)
                {
                    for (const auto& [name, binding] : scope)
                    {
                        visibleAtLambda[name] = binding;  // inner scopes overwrite outer ones
                    }
                }
            }

            void walkChildren(ASTNode* node)
            {
                if (auto* forNode = dynamic_cast<ForNode*>(node))
                {
                    walkFor(forNode);
                    return;
                }
                if (!ast::utils::AstChildren::forEach(node, [this](ASTNode* child) { walk(child); }))
                {
                    unknownNode = true;
                }
            }

            // Execution order: the update runs after the body. The initializer
            // runs once per entry into the loop, so what it declares belongs to
            // the loops around this one.
            void walkFor(ForNode* node)
            {
                const OpenLoop self = loops.back().back();
                loops.back().pop_back();
                walk(node->getInitialization());
                loops.back().push_back(self);
                walk(node->getCondition());
                walk(node->getBody());
                walk(node->getUpdate());
            }

            void declareParameters(ASTNode* node)
            {
                if (auto* lambdaNode = dynamic_cast<LambdaNode*>(node))
                {
                    for (const auto& param : lambdaNode->getParameters()) declare(param.name);
                }
                else if (auto* function = dynamic_cast<FunctionNode*>(node))
                {
                    for (const auto& param : function->getGenericParameters()) declare(param.first);
                }
                else if (auto* method = dynamic_cast<MethodNode*>(node))
                {
                    for (const auto& param : method->getGenericParameters()) declare(param.first);
                }
                else if (auto* ctor = dynamic_cast<ConstructorNode*>(node))
                {
                    for (const auto& param : ctor->getParametersWithTypes()) declare(param.first);
                }
            }

            // A for-each or catch variable is bound when its body starts.
            void declareOnEntry(ASTNode* node)
            {
                if (auto* forEach = dynamic_cast<ForEachNode*>(node))
                {
                    declare(forEach->getVariableName());
                }
                else if (auto* catchNode = dynamic_cast<CatchNode*>(node))
                {
                    declare(catchNode->getVariableName());
                }
            }

            // An assignment stores after its value is evaluated, so a lambda
            // inside that value is created before the store.
            void onExit(ASTNode* node)
            {
                if (auto* assignment = dynamic_cast<AssignmentNode*>(node))
                {
                    assign(assignment);
                }
                else if (auto* unary = dynamic_cast<UnaryOpNode*>(node))
                {
                    step(unary);
                }
                else if (auto* member = dynamic_cast<MemberAssignmentNode*>(node))
                {
                    storeThroughValueClass(member->getObject());
                }
                else if (auto* call = dynamic_cast<MethodCallNode*>(node))
                {
                    storeThroughValueCall(call);
                }
                else if (auto* variable = dynamic_cast<VariableNode*>(node))
                {
                    use(resolve(variable->getName()));
                }
            }

            void assign(AssignmentNode* assignment)
            {
                const std::string& name = assignment->getVariableName();
                if (assignment->getVariableType() != value::ValueType::VOID ||
                    assignment->getDeclaresInferredLocal())
                {
                    declare(name);
                    return;
                }
                Binding* binding = resolve(name);
                store(binding);
                use(binding);
            }

            void step(UnaryOpNode* unary)
            {
                if (unary->getOperator() != token::TokenType::INCREMENT &&
                    unary->getOperator() != token::TokenType::DECREMENT)
                {
                    return;
                }
                if (auto* variable = dynamic_cast<VariableNode*>(unary->getOperand()))
                {
                    store(resolve(variable->getName()));
                }
                else if (auto* member = dynamic_cast<MemberAccessNode*>(unary->getOperand()))
                {
                    storeThroughValueClass(member->getObject());
                }
            }

            // MYT-612: `p.x = v` and `p.x++` write a new value object into p.
            void storeThroughValueClass(ASTNode* object)
            {
                const std::string root = rootVariable(object);
                if (!root.empty() && isValueClassVariable && isValueClassVariable(root))
                {
                    store(resolve(root));
                }
            }

            // MYT-631: `p.bump()` writes p's changed value object back into p.
            void storeThroughValueCall(MethodCallNode* call)
            {
                const std::string root = rootVariable(call->getObject());
                if (!root.empty() && changesValueClassVariable &&
                    changesValueClassVariable(root, fieldPath(call->getObject()), call->getMethodName()))
                {
                    store(resolve(root));
                }
            }

            void declare(const std::string& name)
            {
                if (name.empty())
                {
                    return;
                }
                bindings.emplace_back();
                Binding& binding = bindings.back();
                binding.declSeq = seq;
                binding.loop = loops.back().empty() ? nullptr : loops.back().back().node;
                scopes.back()[name] = &binding;
            }

            // The binding `name` refers to here; a name never declared in the
            // body refers to code outside it.
            Binding* resolve(const std::string& name)
            {
                for (auto it = scopes.rbegin(); it != scopes.rend(); ++it)
                {
                    auto found = it->find(name);
                    if (found != it->end())
                    {
                        return found->second;
                    }
                }
                Binding*& outer = outerBindings[name];
                if (!outer)
                {
                    bindings.emplace_back();
                    outer = &bindings.back();
                }
                return outer;
            }

            void store(Binding* binding)
            {
                if (reachedLambda || openedAfter(binding->declSeq))
                {
                    binding->storedAfterCapture = true;
                }
            }

            void use(Binding* binding)
            {
                if (insideLambda && binding->declSeq < lambdaEntry)
                {
                    binding->usedByLambda = true;
                }
            }

            // A callable opened after the declaration, or a loop around the
            // lambda entered after it: the store can follow the lambda.
            bool openedAfter(size_t declSeq) const
            {
                for (size_t entry : callables)
                {
                    if (entry > declSeq) return true;
                }
                for (const auto& loop : loops.back())
                {
                    if (loop.entrySeq > declSeq && ancestors.count(loop.node) > 0) return true;
                }
                return false;
            }

            void classify(const std::string& name, const Binding& binding, CaptureStability& out) const
            {
                const bool perIteration = binding.loop && ancestors.count(binding.loop) > 0;
                if (perIteration && !binding.storedAfterCapture)
                {
                    out.byValueNames.insert(name);
                    return;
                }
                if (perIteration && binding.usedByLambda)
                {
                    out.reassignedNames.insert(name);
                }
                if (binding.storedAfterCapture)
                {
                    out.unstableNames.insert(name);
                }
            }
        };
    }

    CaptureStability LambdaCaptureStability::analyze(ast::ASTNode* body, const ast::ASTNode* lambda,
                                                     const ValueClassVariable& isValueClassVariable,
                                                     const ValueClassCall& changesValueClassVariable)
    {
        CaptureStability result;
        AncestorFinder finder{lambda};
        finder.walk(body);
        if (!finder.found || finder.unknownNode)
        {
            result.allUnstable = true;
            return result;
        }
        BindingWalker walker(lambda, finder.ancestors, isValueClassVariable, changesValueClassVariable);
        walker.walk(body);
        if (walker.unknownNode)
        {
            result.allUnstable = true;
            return result;
        }
        return walker.result();
    }
}
