#include "EntryFiles.hpp"
#include <algorithm>
#include <filesystem>
#include <memory>
#include <unordered_set>
#include "DependencyGraphBuilder.hpp"
#include "ProjectConfig.hpp"
#include "../ast/nodes/annotations/AnnotationDeclarationNode.hpp"
#include "../ast/nodes/classes/ClassNode.hpp"
#include "../ast/nodes/classes/InterfaceNode.hpp"
#include "../ast/nodes/functions/FunctionNode.hpp"
#include "../ast/nodes/statements/ImportNode.hpp"
#include "../ast/nodes/statements/ProgramNode.hpp"
#include "../services/ParsedFiles.hpp"

namespace project
{
    namespace
    {
        bool isDeclaration(const std::unique_ptr<ast::ASTNode>& statement)
        {
            const ast::ASTNode* node = statement.get();
            return dynamic_cast<const ast::nodes::statements::ImportNode*>(node) ||
                   dynamic_cast<const ast::nodes::classes::ClassNode*>(node) ||
                   dynamic_cast<const ast::nodes::classes::InterfaceNode*>(node) ||
                   dynamic_cast<const ast::nodes::functions::FunctionNode*>(node) ||
                   dynamic_cast<const ast::nodes::annotations::AnnotationDeclarationNode*>(node);
        }

        bool onlyDeclares(const ast::ASTNode* file)
        {
            const auto* program = dynamic_cast<const ast::nodes::statements::ProgramNode*>(file);
            return program && std::all_of(program->getStatements().begin(), program->getStatements().end(), isDeclaration);
        }
    }

    std::vector<std::string> EntryFiles::others(
        const ProjectConfig& config,
        const std::unordered_map<std::string, std::string>& workspaceAliases,
        const std::vector<std::string>& additionalRoots,
        services::ParsedFiles& parsedFiles)
    {
        DependencyGraphBuilder builder;
        builder.followAllImports();  // what may be imported was decided by the compile
        const auto roots = builder.build(config, workspaceAliases, additionalRoots).roots();
        const std::unordered_set<std::string> entries(roots.begin(), roots.end());

        std::vector<std::string> others;
        for (const auto& source : config.resolvedSourceFiles)
        {
            if (entries.count(std::filesystem::canonical(source).string())) continue;
            if (onlyDeclares(parsedFiles.copyOf(source).get())) others.push_back(source);
        }
        return others;
    }
}
