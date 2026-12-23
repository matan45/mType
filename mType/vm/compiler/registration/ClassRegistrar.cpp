#include "ClassRegistrar.hpp"
#include "../validation/CompileTimeValidator.hpp"
#include "../../../ast/nodes/statements/ProgramNode.hpp"
#include "../../../ast/nodes/statements/BlockNode.hpp"
#include "../../../ast/nodes/statements/ImportNode.hpp"
#include "../../../types/TypeSubstitutionService.hpp"

namespace vm::compiler::registration
{
    ClassRegistrar::ClassRegistrar(
        std::shared_ptr<environment::Environment> environment,
        bytecode::BytecodeProgram& program,
        TypeDeclarations& typeDeclarations,
        InterfaceRegistrar* interfaceRegistrar
    )
        : environment(environment)
        , program(program)
        , interfaceRegistrar(interfaceRegistrar)
        , inheritanceValidator(std::make_unique<ClassInheritanceValidator>(environment->getClassRegistry()))
        , typeSubstitutionService(std::make_shared<::types::TypeSubstitutionService>())
        , typeDeclarations(typeDeclarations)
    {
    }

    void ClassRegistrar::beginProgram()
    {
        methodsChangingThis.clear();
        implementsValidated.clear();
    }

    void ClassRegistrar::registerClassesForBytecode(ast::ASTNode* node)
    {
        if (!node) return;
        if (auto classNode = dynamic_cast<ast::ClassNode*>(node))
        {
            registerSingleClass(classNode);
            return;
        }

        if (auto programNode = dynamic_cast<ast::ProgramNode*>(node))
        {
            for (const auto& statement : programNode->getStatements())
            {
                registerClassesForBytecode(statement.get());
            }
        }
        else if (auto blockNode = dynamic_cast<ast::BlockNode*>(node))
        {
            for (const auto& statement : blockNode->getStatements())
            {
                registerClassesForBytecode(statement.get());
            }
        }
        else if (auto importNode = dynamic_cast<ast::nodes::statements::ImportNode*>(node))
        {
            if (importNode->isResolved() && importNode->getImportedAST())
            {
                registerClassesForBytecode(importNode->getImportedAST());
            }
        }
    }

    void ClassRegistrar::validateAllClassesHaveBytecode(ast::ASTNode* node)
    {
        if (!node || !compileTimeValidator) return;

        if (auto classNode = dynamic_cast<ast::ClassNode*>(node))
        {
            compileTimeValidator->validateAllMethodsHaveBytecode(
                classNode->getClassName(),
                classNode->getLocation()
            );
            return;
        }

        if (auto programNode = dynamic_cast<ast::ProgramNode*>(node))
        {
            for (const auto& statement : programNode->getStatements())
            {
                validateAllClassesHaveBytecode(statement.get());
            }
        }
        else if (auto blockNode = dynamic_cast<ast::BlockNode*>(node))
        {
            for (const auto& statement : blockNode->getStatements())
            {
                validateAllClassesHaveBytecode(statement.get());
            }
        }
        else if (auto importNode = dynamic_cast<ast::nodes::statements::ImportNode*>(node))
        {
            if (importNode->isResolved() && importNode->getImportedAST())
            {
                validateAllClassesHaveBytecode(importNode->getImportedAST());
            }
        }
    }

    void ClassRegistrar::validateImplementedInterfaces(ast::ASTNode* node)
    {
        if (!node) return;

        if (auto classNode = dynamic_cast<ast::ClassNode*>(node))
        {
            validateSingleClassImplements(classNode);
            return;
        }

        if (auto programNode = dynamic_cast<ast::ProgramNode*>(node))
        {
            for (const auto& statement : programNode->getStatements())
            {
                validateImplementedInterfaces(statement.get());
            }
        }
        else if (auto blockNode = dynamic_cast<ast::BlockNode*>(node))
        {
            for (const auto& statement : blockNode->getStatements())
            {
                validateImplementedInterfaces(statement.get());
            }
        }
        else if (auto importNode = dynamic_cast<ast::nodes::statements::ImportNode*>(node))
        {
            if (importNode->isResolved() && importNode->getImportedAST())
            {
                validateImplementedInterfaces(importNode->getImportedAST());
            }
        }
    }

    void ClassRegistrar::validateSingleClassImplements(ast::ClassNode* classNode)
    {
        if (!interfaceRegistrar) return;

        // Only check classes registered from THIS node. Built-in and library
        // classes that registerSingleClass skipped have no entry.
        const auto* first = typeDeclarations.find(classNode->getClassName());
        if (!first || first->node != classNode) return;

        // Imported files are linked (and so reach here) a second time.
        if (!implementsValidated.insert(classNode).second) return;

        auto classDef = environment->findClass(classNode->getClassName());
        if (!classDef || classDef->getImplementedInterfaces().empty()) return;

        interfaceRegistrar->validateInterfaceImplementations(classDef, classNode);
    }

    void ClassRegistrar::linkParentClasses(ast::ASTNode* node)
    {
        if (!node) return;

        if (auto classNode = dynamic_cast<ast::ClassNode*>(node))
        {
            linkSingleClass(classNode);
            return;
        }

        if (auto programNode = dynamic_cast<ast::ProgramNode*>(node))
        {
            for (const auto& statement : programNode->getStatements())
            {
                linkParentClasses(statement.get());
            }
        }
        else if (auto blockNode = dynamic_cast<ast::BlockNode*>(node))
        {
            for (const auto& statement : blockNode->getStatements())
            {
                linkParentClasses(statement.get());
            }
        }
        else if (auto importNode = dynamic_cast<ast::nodes::statements::ImportNode*>(node))
        {
            if (importNode->isResolved() && importNode->getImportedAST())
            {
                linkParentClasses(importNode->getImportedAST());
            }
        }
    }
}
