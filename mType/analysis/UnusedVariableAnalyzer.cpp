#include "UnusedVariableAnalyzer.hpp"

#include <string>
#include <utility>
#include <vector>
#include "../ast/nodes/classes/ClassNode.hpp"
#include "../ast/nodes/classes/ConstructorNode.hpp"
#include "../ast/nodes/classes/InterfaceNode.hpp"
#include "../ast/nodes/classes/MethodNode.hpp"
#include "../ast/nodes/expressions/LambdaNode.hpp"
#include "../ast/nodes/expressions/VariableNode.hpp"
#include "../ast/nodes/functions/FunctionCallNode.hpp"
#include "../ast/nodes/functions/FunctionNode.hpp"
#include "../ast/nodes/statements/AssignmentNode.hpp"
#include "../ast/nodes/statements/BlockNode.hpp"
#include "../ast/nodes/statements/CaseNode.hpp"
#include "../ast/nodes/statements/CatchNode.hpp"
#include "../ast/nodes/statements/ForEachNode.hpp"
#include "../ast/nodes/statements/ForNode.hpp"
#include "../ast/nodes/statements/ImportNode.hpp"
#include "../ast/nodes/statements/MatchCaseNode.hpp"
#include "../ast/nodes/statements/ProgramNode.hpp"
#include "../ast/nodes/statements/SwitchNode.hpp"
#include "../ast/utils/AstChildren.hpp"
#include "../diagnostics/DiagnosticBuilder.hpp"
#include "../diagnostics/ErrorCodeRegistry.hpp"

namespace analysis
{
    namespace
    {
        using ast::utils::AstChildren;

        bool isDeclaration(const ast::ASTNode* statement)
        {
            return dynamic_cast<const ast::FunctionNode*>(statement) || dynamic_cast<const ast::ClassNode*>(statement) ||
                   dynamic_cast<const ast::InterfaceNode*>(statement);
        }

        bool declaresVariable(const ast::AssignmentNode& node)
        {
            return node.getVariableType() != value::ValueType::VOID || !node.getClassName().empty();
        }

        class Walker
        {
        public:
            std::vector<diagnostics::Diagnostic> warnings;

            void walk(ast::ASTNode* node)
            {
                if (auto* program = dynamic_cast<ast::ProgramNode*>(node)) return walkProgram(*program);
                if (auto* variable = dynamic_cast<ast::VariableNode*>(node)) return use(variable->getName());
                if (auto* assignment = dynamic_cast<ast::AssignmentNode*>(node)) return walkAssignment(*assignment);
                // A lambda held by a variable is called as a function.
                if (auto* call = dynamic_cast<ast::FunctionCallNode*>(node)) use(call->getFunctionName());
                if (!opensScope(node)) return walkChildren(node);
                scopes.emplace_back();
                declareNamesOf(node);
                walkChildren(node);
                leaveScope();
            }

        private:
            struct Declaration
            {
                std::string name;
                errors::SourceLocation location;
                bool isUsed;
            };
            using Scope = std::vector<Declaration>;
            std::vector<Scope> scopes;

            static bool opensScope(const ast::ASTNode* node)
            {
                return dynamic_cast<const ast::BlockNode*>(node) || dynamic_cast<const ast::FunctionNode*>(node) ||
                       dynamic_cast<const ast::MethodNode*>(node) || dynamic_cast<const ast::ConstructorNode*>(node) ||
                       dynamic_cast<const ast::LambdaNode*>(node) || dynamic_cast<const ast::ForNode*>(node) ||
                       dynamic_cast<const ast::ForEachNode*>(node) || dynamic_cast<const ast::CatchNode*>(node) ||
                       dynamic_cast<const ast::SwitchNode*>(node) || dynamic_cast<const ast::MatchCaseNode*>(node);
            }

            // Names given by the construct, not by a declaration of the
            // script: they hide outer ones and are never reported.
            void declareNamesOf(const ast::ASTNode* node)
            {
                const auto bind = [this](const std::string& name) { scopes.back().push_back({name, {}, true}); };
                if (auto* n = dynamic_cast<const ast::FunctionNode*>(node))
                    for (const auto& parameter : n->getGenericParameters()) bind(parameter.first);
                if (auto* n = dynamic_cast<const ast::MethodNode*>(node))
                    for (const auto& parameter : n->getGenericParameters()) bind(parameter.first);
                if (auto* n = dynamic_cast<const ast::ConstructorNode*>(node))
                    for (const auto& parameter : n->getParametersWithTypes()) bind(parameter.first);
                if (auto* n = dynamic_cast<const ast::LambdaNode*>(node))
                    for (const auto& parameter : n->getParameters()) bind(parameter.name);
                if (auto* n = dynamic_cast<const ast::ForEachNode*>(node)) bind(n->getVariableName());
                if (auto* n = dynamic_cast<const ast::CatchNode*>(node)) bind(n->getVariableName());
                if (auto* n = dynamic_cast<const ast::MatchCaseNode*>(node)) bind(n->getBindingName());
            }

            void walkChildren(ast::ASTNode* node)
            {
                if (!AstChildren::forEach(node, [this](ast::ASTNode* child) { walk(child); }))
                {
                    useEverything();
                }
            }

            // Functions and classes last: they may read a variable that is
            // declared after them.
            void walkProgram(ast::ProgramNode& program)
            {
                scopes.emplace_back();
                bool runsCode = false;
                for (const auto& statement : program.getStatements())
                {
                    if (!statement || isDeclaration(statement.get())) continue;
                    auto* assignment = dynamic_cast<ast::AssignmentNode*>(statement.get());
                    runsCode = runsCode || (!dynamic_cast<ast::ImportNode*>(statement.get()) &&
                                            !(assignment && declaresVariable(*assignment)));
                    walk(statement.get());
                }
                for (const auto& statement : program.getStatements())
                {
                    if (statement && isDeclaration(statement.get())) walk(statement.get());
                }
                // A file that only declares is there to be imported.
                if (!runsCode) useEverything();
                leaveScope();
            }

            void walkAssignment(ast::AssignmentNode& node)
            {
                if (node.getValue()) walk(node.getValue());
                if (!declaresVariable(node)) return use(node.getVariableName());
                scopes.back().push_back({node.getVariableName(), node.getLocation(),
                                         node.getIsStatic() || node.getVariableName().starts_with('_')});
            }

            void use(const std::string& name)
            {
                for (auto scope = scopes.rbegin(); scope != scopes.rend(); ++scope)
                {
                    for (auto declaration = scope->rbegin(); declaration != scope->rend(); ++declaration)
                    {
                        if (declaration->name != name) continue;
                        declaration->isUsed = true;
                        return;
                    }
                }
            }

            void useEverything()
            {
                for (auto& scope : scopes)
                    for (auto& declaration : scope) declaration.isUsed = true;
            }

            void leaveScope()
            {
                for (const auto& declaration : scopes.back())
                {
                    if (!declaration.isUsed) warnings.push_back(warningFor(declaration));
                }
                scopes.pop_back();
            }

            static diagnostics::Diagnostic warningFor(const Declaration& declaration)
            {
                diagnostics::Suggestion rename;
                rename.label = "rename to '_" + declaration.name + "'";
                rename.renderedHint = "prefix with '_' to mark intentionally unused";
                rename.edits.push_back(diagnostics::TextEdit{declaration.location, declaration.location, "_"});
                rename.applicability = diagnostics::FixApplicability::MachineApplicable;
                diagnostics::Diagnostic diagnostic = diagnostics::DiagnosticBuilder(diagnostics::codes::UnusedVariable)
                    .withMessage("unused variable '" + declaration.name + "'")
                    .withPrimary(declaration.location, "declared but never read")
                    .withSuggestion(std::move(rename))
                    .withSourceException("UnusedVariableAnalyzer")
                    .build();
                diagnostic.tags.push_back(1); // LSP DiagnosticTag::Unnecessary
                return diagnostic;
            }
        };
    }

    std::vector<diagnostics::Diagnostic> UnusedVariableAnalyzer::analyze(ast::ASTNode* program)
    {
        if (!program) return {};
        Walker walker;
        walker.walk(program);
        return std::move(walker.warnings);
    }
}