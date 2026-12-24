#include "DefiniteAssignmentPass.hpp"

#include <algorithm>
#include <cstdint>
#include <utility>
#include "../analysis/AstChildren.hpp"
#include "../analysis/ClosureAssignmentScan.hpp"
#include "../types/TypeParameterNullability.hpp"
#include "../../../ast/nodes/classes/ClassNode.hpp"
#include "../../../ast/nodes/classes/ConstructorNode.hpp"
#include "../../../ast/nodes/classes/FieldNode.hpp"
#include "../../../ast/nodes/classes/MethodNode.hpp"
#include "../../../ast/nodes/classes/SuperConstructorCallNode.hpp"
#include "../../../ast/nodes/expressions/LambdaNode.hpp"
#include "../../../ast/nodes/expressions/VariableNode.hpp"
#include "../../../ast/nodes/functions/FunctionNode.hpp"
#include "../../../ast/nodes/statements/AssignmentNode.hpp"
#include "../../../ast/nodes/statements/BlockNode.hpp"
#include "../../../ast/nodes/statements/ImportNode.hpp"
#include "../../../ast/nodes/statements/ProgramNode.hpp"
#include "../../../ast/utils/ImportClosure.hpp"
#include "../../../errors/TypeException.hpp"

namespace vm::compiler::validation
{
    namespace
    {
        // A name that is not checked: it always has a value, or may have one.
        constexpr size_t UNCHECKED = SIZE_MAX;
    }

    DefiniteAssignmentPass::DefiniteAssignmentPass(Report report)
        : report(std::move(report))
    {
    }

    void DefiniteAssignmentPass::requireAssigned(ast::ASTNode* root)
    {
        DefiniteAssignmentPass pass([](const std::string& message, const ast::SourceLocation& location) {
            throw errors::TypeException(message, location);
        });
        pass.run(root);
    }

    void DefiniteAssignmentPass::run(ast::ASTNode* root)
    {
        if (!root)
        {
            return;
        }
        collectFunctionAssignments(root);
        enteredFiles.insert(root);
        visit(root);
        reportReads();
    }

    void DefiniteAssignmentPass::collectFunctionAssignments(ast::ASTNode* root)
    {
        ast::utils::forEachStatementInClosure(root, [this](ast::ASTNode* statement) {
            if (!dynamic_cast<ast::FunctionNode*>(statement) && !dynamic_cast<ast::ClassNode*>(statement))
            {
                return;
            }
            const auto stored = analysis::ClosureAssignmentScan::storedByNestedCallables(statement);
            assignedByFunctions.insert(stored.names.begin(), stored.names.end());
            functionsUnknown = functionsUnknown || stored.unknown;
        });
    }

    void DefiniteAssignmentPass::reportReads()
    {
        for (const auto& read : reads)
        {
            auto& variable = variables[read.variable];
            if (variable.reported || variable.lastAssignedAt >= read.from)
            {
                continue;
            }
            variable.reported = true;
            report("Variable '" + variable.name + "' of type '" + variable.type +
                       "' is read before it is assigned. Assign it on every path first, or declare it as '" +
                       variable.type + "?'.",
                   read.location);
        }
    }

    void DefiniteAssignmentPass::declareAssigned(const std::string& name)
    {
        frame.scopes.back()[name] = UNCHECKED;
    }

    void DefiniteAssignmentPass::declareUnassigned(const ast::AssignmentNode& declaration)
    {
        const std::string& name = declaration.getVariableName();
        const bool changedElsewhere = atTopLevel && (functionsUnknown || assignedByFunctions.count(name) > 0);
        if (changedElsewhere || !startsAsNull(declaration))
        {
            declareAssigned(name);
            return;
        }
        const size_t index = variables.size();
        variables.push_back({name, declaration.getClassName(), ++clock});
        frame.scopes.back()[name] = index;
        if (frame.flow.reachable)
        {
            frame.flow.unassigned.insert(index);
        }
    }

    bool DefiniteAssignmentPass::startsAsNull(const ast::AssignmentNode& declaration) const
    {
        const auto type = declaration.getVariableType();
        if (declaration.isNullableType() || declaration.getClassName().empty() ||
            (type != value::ValueType::OBJECT && type != value::ValueType::ARRAY))
        {
            return false;
        }
        for (auto parameters = typeParameters.rbegin(); parameters != typeParameters.rend(); ++parameters)
        {
            const int nullability = types::typeParamNullability(**parameters, declaration.getClassName());
            if (nullability != -1)
            {
                return nullability == 0;
            }
        }
        return true;
    }

    size_t DefiniteAssignmentPass::find(const std::string& name) const
    {
        for (auto scope = frame.scopes.rbegin(); scope != frame.scopes.rend(); ++scope)
        {
            if (const auto found = scope->find(name); found != scope->end())
            {
                return found->second;
            }
        }
        return UNCHECKED;
    }

    void DefiniteAssignmentPass::assign(const std::string& name)
    {
        const size_t index = find(name);
        if (index != UNCHECKED)
        {
            variables[index].lastAssignedAt = ++clock;
            frame.flow.unassigned.erase(index);
        }
    }

    void DefiniteAssignmentPass::read(const ast::VariableNode& variable)
    {
        const size_t index = find(variable.getName());
        if (index == UNCHECKED || frame.flow.unassigned.count(index) == 0)
        {
            return;
        }
        size_t from = SIZE_MAX;
        if (index < frame.firstOwnVariable)
        {
            // Captured: the lambda runs at some time after it, or after the
            // start of a loop that repeats it.
            from = *std::upper_bound(frame.repeats.begin(), frame.repeats.end(), variables[index].declaredAt);
        }
        reads.push_back({index, from, variable.getLocation()});
    }

    void DefiniteAssignmentPass::visit(ast::ASTNode* node)
    {
        if (node && !visitDeclaration(node) && !visitVariableUse(node) && !visitBranch(node) &&
            !visitLoop(node) && !visitJump(node))
        {
            analysis::AstChildren::forEach(node, [this](ast::ASTNode* child) { visit(child); });
        }
    }

    void DefiniteAssignmentPass::visitAll(const Statements& statements)
    {
        for (const auto& statement : statements)
        {
            visit(statement.get());
        }
    }

    void DefiniteAssignmentPass::visitScoped(ast::ASTNode* body)
    {
        frame.scopes.emplace_back();
        visit(body);
        frame.scopes.pop_back();
    }

    bool DefiniteAssignmentPass::visitDeclaration(ast::ASTNode* node)
    {
        if (auto* block = dynamic_cast<ast::BlockNode*>(node))
        {
            frame.scopes.emplace_back();
            visitAll(block->getStatements());
            frame.scopes.pop_back();
        }
        else if (auto* import = dynamic_cast<ast::ImportNode*>(node))
        {
            // The file's top-level code runs here, after that of the files it
            // imports, all in the same global scope.
            auto* imported = dynamic_cast<ast::ProgramNode*>(import->getImportedAST());
            for (const auto* file : ast::utils::collectProgramClosure(imported, enteredFiles))
            {
                visitAll(file->getStatements());
            }
        }
        else if (auto* function = dynamic_cast<ast::FunctionNode*>(node))
        {
            visitCallable({function->getBodyPtr()}, function->getGenericTypeParameters());
        }
        else if (auto* declared = dynamic_cast<ast::ClassNode*>(node))
        {
            visitClass(*declared);
        }
        else if (auto* lambda = dynamic_cast<ast::LambdaNode*>(node))
        {
            visitLambda(*lambda);
        }
        else
        {
            return false;
        }
        return true;
    }

    bool DefiniteAssignmentPass::visitVariableUse(ast::ASTNode* node)
    {
        if (auto* variable = dynamic_cast<ast::VariableNode*>(node))
        {
            read(*variable);
            return true;
        }
        auto* assignment = dynamic_cast<ast::AssignmentNode*>(node);
        if (!assignment)
        {
            return false;
        }
        visit(assignment->getValue());
        if (assignment->getVariableType() == value::ValueType::VOID)
        {
            assign(assignment->getVariableName());
        }
        else if (assignment->getValue())
        {
            declareAssigned(assignment->getVariableName());
        }
        else
        {
            declareUnassigned(*assignment);
        }
        return true;
    }

    void DefiniteAssignmentPass::visitCallable(std::initializer_list<ast::ASTNode*> parts,
                                               const TypeParameters& parameters)
    {
        Frame outer = std::exchange(frame, Frame{});
        const bool wasTopLevel = std::exchange(atTopLevel, false);
        typeParameters.push_back(&parameters);
        for (auto* part : parts)
        {
            visit(part);
        }
        typeParameters.pop_back();
        atTopLevel = wasTopLevel;
        frame = std::move(outer);
    }

    void DefiniteAssignmentPass::visitClass(const ast::ClassNode& node)
    {
        static const TypeParameters none;
        typeParameters.push_back(&node.getGenericParameters());
        for (const auto& member : node.getFields())
        {
            if (auto* field = dynamic_cast<ast::FieldNode*>(member.get()))
            {
                visitCallable({field->getInitialValue()}, none);
            }
        }
        for (const auto& member : node.getConstructors())
        {
            if (auto* constructor = dynamic_cast<ast::ConstructorNode*>(member.get()))
            {
                visitCallable({constructor->getSuperInitializer(), constructor->getBodyPtr()}, none);
            }
        }
        for (const auto& member : node.getMethods())
        {
            if (auto* method = dynamic_cast<ast::MethodNode*>(member.get()))
            {
                visitCallable({method->getBodyPtr()}, method->getGenericTypeParameters());
            }
        }
        typeParameters.pop_back();
    }

    void DefiniteAssignmentPass::visitLambda(const ast::LambdaNode& lambda)
    {
        const AssignmentFlow before = frame.flow;
        const size_t start = ++clock;
        auto targets = std::exchange(frame.targets, {});
        const size_t firstOwnVariable = std::exchange(frame.firstOwnVariable, variables.size());
        frame.repeats.push_back(start);
        frame.scopes.emplace_back();
        for (const auto& parameter : lambda.getParameters())
        {
            declareAssigned(parameter.name);
        }
        visit(lambda.getBody());
        frame.scopes.pop_back();
        frame.repeats.pop_back();
        frame.firstOwnVariable = firstOwnVariable;
        frame.targets = std::move(targets);

        frame.flow = before;
        for (const size_t index : before.unassigned)
        {
            if (variables[index].lastAssignedAt > start)
            {
                frame.flow.unassigned.erase(index);
            }
        }
    }
}
