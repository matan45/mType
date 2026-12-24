#include "ImportHelper.hpp"

namespace vm::compiler
{
    std::vector<ast::ImportNode*> ImportHelper::programLevelImports(ast::ASTNode* file) const
    {
        std::vector<ast::ImportNode*> imports;
        const auto* program = dynamic_cast<const ast::ProgramNode*>(file);
        if (!program) return imports;
        for (const auto& statement : program->getStatements())
        {
            // Library imports are resolved by LibraryLinker at project build time.
            auto* import = dynamic_cast<ast::ImportNode*>(statement.get());
            if (import && !import->isLibraryImport()) imports.push_back(import);
        }
        return imports;
    }

    void ImportHelper::collectExportedSymbols(ast::ASTNode* ast,
                                             const std::string& filePath,
                                             std::shared_ptr<environment::registry::ExportRegistry> exportRegistry)
    {
        if (!ast) return;

        // Handle ProgramNode - traverse all statements
        if (auto programNode = dynamic_cast<ast::ProgramNode*>(ast))
        {
            const auto& statements = programNode->getStatements();
            for (const auto& stmt : statements)
            {
                collectExportedSymbolsFromNode(stmt.get(), filePath, exportRegistry);
            }
        }
        else
        {
            collectExportedSymbolsFromNode(ast, filePath, exportRegistry);
        }
    }

    void ImportHelper::collectExportedSymbolsFromNode(ast::ASTNode* node,
                                                      const std::string& filePath,
                                                      std::shared_ptr<environment::registry::ExportRegistry> exportRegistry)
    {
        using namespace ast;
        using namespace environment::registry;

        if (!node) return;

        // Register class
        if (auto classNode = dynamic_cast<ast::ClassNode*>(node))
        {
            exportRegistry->registerSymbol(
                filePath,
                classNode->getClassName(),
                ExportedSymbolType::CLASS,
                classNode->getVisibility()
            );
        }
        // Register interface
        else if (auto interfaceNode = dynamic_cast<ast::InterfaceNode*>(node))
        {
            exportRegistry->registerSymbol(
                filePath,
                interfaceNode->getName(),
                ExportedSymbolType::INTERFACE,
                interfaceNode->getVisibility()
            );
        }
        // Register function
        else if (auto functionNode = dynamic_cast<ast::FunctionNode*>(node))
        {
            exportRegistry->registerSymbol(
                filePath,
                functionNode->getName(),
                ExportedSymbolType::FUNCTION,
                functionNode->getVisibility()
            );
        }
        // Register variable (top-level declarations)
        else if (auto assignmentNode = dynamic_cast<ast::AssignmentNode*>(node))
        {
            exportRegistry->registerSymbol(
                filePath,
                assignmentNode->getVariableName(),
                ExportedSymbolType::VARIABLE,
                assignmentNode->getVisibility()
            );
        }
    }
}
