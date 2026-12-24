#include "ImportResolver.hpp"
#include "ImportManager.hpp"
#include "../ast/nodes/statements/ImportNode.hpp"
#include "../ast/nodes/statements/ProgramNode.hpp"
#include "../ast/nodes/statements/BlockNode.hpp"
#include "../ast/nodes/classes/ClassNode.hpp"
#include "../environment/registry/ClassDefinition.hpp"
#include "../environment/registry/FunctionDefinition.hpp"
#include "../ast/utils/ImportClosure.hpp"
#include "../errors/FileException.hpp"
#include <stdexcept>

namespace services
{
    namespace
    {
        // Only a project build links the libraries that `import lib` names.
        void rejectLibraryImports(ast::ASTNode* file)
        {
            for (const auto* import : ast::utils::importsIn(file))
            {
                if (!import->isLibraryImport()) continue;
                throw errors::FileException("Cannot import library '" + import->getLibraryName() +
                                                "' here: only a project build links libraries",
                                            import->getLocation());
            }
        }
    }

    ImportResolver::ImportResolver(std::shared_ptr<environment::Environment> env)
        : environment(env)
    {
    }

    ImportResolver::~ImportResolver() = default;

    void ImportResolver::resolveImports(ast::ASTNode* ast)
    {
        // This ensures that all ImportNode objects have their importedAST set
        // before bytecode compilation
        if (!ast) return;

        auto importManager = environment->getImportManager();
        if (!importManager)
        {
            throw std::runtime_error("ImportManager not available for import resolution");
        }

        rejectLibraryImports(ast);
        importManager->resolveAllImports(ast, [this](ast::ASTNode* file) {
            rejectLibraryImports(file);
            preRegisterClassDefinitions(file);
        });
    }

    void ImportResolver::preRegisterClassDefinitions(ast::ASTNode* node)
    {
        if (!node) return;

        // Check if this node is a ClassNode
        if (auto classNode = dynamic_cast<ast::ClassNode*>(node))
        {
            std::string className = classNode->getClassName();

            // Note: In bytecode mode, classes are registered during compilation by BytecodeCompiler's ClassRegistrar
            // This pre-registration is no longer needed since we're bytecode-only

            // Register static methods as global functions
            registerStaticMethodsAsGlobalFunctions(className, classNode);

            return; // No need to traverse children of ClassNode
        }

        // Recursively process child nodes
        if (auto programNode = dynamic_cast<ast::ProgramNode*>(node))
        {
            for (const auto& statement : programNode->getStatements())
            {
                preRegisterClassDefinitions(statement.get());
            }
        }
        else if (auto blockNode = dynamic_cast<ast::BlockNode*>(node))
        {
            for (const auto& statement : blockNode->getStatements())
            {
                preRegisterClassDefinitions(statement.get());
            }
        }
        // Add other node types that may contain ClassNodes as needed
    }

    void ImportResolver::registerStaticMethodsAsGlobalFunctions(const std::string& className,
                                                                ast::ClassNode* classNode)
    {
        auto classDef = environment->findClass(className);
        if (!classDef) return;

        auto funcRegistry = environment->getFunctionRegistry();
        if (!funcRegistry) return;

        const auto& staticMethods = classDef->getStaticMethods();

        for (const auto& [methodName, overloads] : staticMethods)
        {
            std::string qualifiedName = className + "::" + methodName;

            for (const auto& method : overloads)
            {
                if (!method) continue;

                auto funcDef = std::make_shared<runtimeTypes::global::FunctionDefinition>(
                    qualifiedName,
                    method->getReturnType(),
                    method->getParametersWithTypes()
                );

                funcDef->setBody(method->getBodyPtr());
                funcRegistry->registerFunction(qualifiedName, funcDef);
            }
        }
    }
}
