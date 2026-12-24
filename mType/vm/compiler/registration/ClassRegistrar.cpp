#include "ClassRegistrar.hpp"
#include "InterfaceRedeclarationValidator.hpp"
#include "../BytecodeCompiler.hpp"
#include "../../../analysis/OverrideAnnotationChecker.hpp"
#include "../validation/CompileTimeValidator.hpp"
#include "../../../ast/utils/ImportClosure.hpp"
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
        inheritanceValidated.clear();
    }

    void ClassRegistrar::registerClassesForBytecode(ast::ASTNode* node)
    {
        ast::utils::forEachStatementInClosure(node, [this](ast::ASTNode* statement) {
            if (auto* classNode = dynamic_cast<ast::ClassNode*>(statement)) registerSingleClass(classNode);
        });
    }

    void ClassRegistrar::validateAllClassesHaveBytecode(ast::ASTNode* node)
    {
        if (!compileTimeValidator) return;

        ast::utils::forEachStatementInClosure(node, [this](ast::ASTNode* statement) {
            if (auto* classNode = dynamic_cast<ast::ClassNode*>(statement))
            {
                compileTimeValidator->validateAllMethodsHaveBytecode(classNode->getClassName(),
                                                                     classNode->getLocation());
            }
        });
    }

    void ClassRegistrar::validateInheritedContracts(ast::ASTNode* node)
    {
        ast::utils::forEachStatementInClosure(node, [this](ast::ASTNode* statement) {
            if (auto* classNode = dynamic_cast<ast::ClassNode*>(statement))
            {
                validateSingleClassInheritance(classNode);
            }
            // Imported files are linked (and so reach here) a second time.
            else if (auto* interfaceNode = dynamic_cast<ast::nodes::classes::InterfaceNode*>(statement);
                     interfaceNode && inheritanceValidated.insert(interfaceNode).second)
            {
                InterfaceRedeclarationValidator(environment).validate(*interfaceNode);
            }
        });
    }

    void ClassRegistrar::validateSingleClassInheritance(ast::ClassNode* classNode)
    {
        // Only check classes registered from THIS node. Built-in and library
        // classes that registerSingleClass skipped have no entry.
        const auto* first = typeDeclarations.find(classNode->getClassName());
        if (!first || first->node != classNode) return;

        // Imported files are linked (and so reach here) a second time.
        if (!inheritanceValidated.insert(classNode).second) return;

        auto classDef = environment->findClass(classNode->getClassName());
        if (!classDef) return;

        validateMethodOverrides(classDef);
        if (compiler_)
        {
            // MYT-50: missing-@Override warnings.
            for (auto& warning : ::analysis::OverrideAnnotationChecker::check(*classDef))
            {
                compiler_->addWarning(std::move(warning));
            }
        }
        if (!interfaceRegistrar || classDef->getImplementedInterfaces().empty()) return;
        interfaceRegistrar->validateInterfaceImplementations(classDef, classNode);
    }

    void ClassRegistrar::linkParentClasses(ast::ASTNode* node)
    {
        ast::utils::forEachStatementInClosure(node, [this](ast::ASTNode* statement) {
            if (auto* classNode = dynamic_cast<ast::ClassNode*>(statement)) linkSingleClass(classNode);
        });
        // A parent may be declared after its child: what looks at the parents
        // of a parent waits until every class is linked.
        ast::utils::forEachStatementInClosure(node, [this](ast::ASTNode* statement) {
            if (auto* classNode = dynamic_cast<ast::ClassNode*>(statement)) checkLinkedClass(classNode);
        });
    }
}