#pragma once

#include "../../../mType/environment/Environment.hpp"
#include "../../../mType/ast/ASTNode.hpp"
#include <memory>
#include <unordered_map>
#include <string>
#include <vector>

namespace ast::nodes::classes { class ClassNode; }
namespace ast::nodes::annotations { class AnnotationDeclarationNode; }
namespace runtimeTypes::klass { class ClassDefinition; }

namespace mtype::lsp {

// Forward declaration of shared symbol location type
struct SymbolLocationInfo;

/// @brief Utility that traverses the AST and registers symbols in the environment
/// Registers classes, functions, and interfaces with their locations, and
/// user-declared annotations (MYT-533; no location recorded)
class SymbolRegistrationVisitor {
public:
    explicit SymbolRegistrationVisitor(std::shared_ptr<environment::Environment> env);

    /// Registers every non-null program into `env` and returns the symbol
    /// locations. The walk only reads the AST, so registering the same
    /// (retained) AST into a fresh environment gives the same result
    /// (MYT-426). Throws whatever processProgram throws.
    static std::unordered_map<std::string, SymbolLocationInfo> registerPrograms(
        const std::vector<std::unique_ptr<ast::ASTNode>>& programs,
        const std::string& uri,
        std::shared_ptr<environment::Environment> env);

    // Process a program node and register all symbols
    void processProgram(ast::ASTNode* programNode, const std::string& uri);

    const std::unordered_map<std::string, SymbolLocationInfo>& getSymbolLocations() const {
        return symbolLocations_;
    }

private:
    std::shared_ptr<environment::Environment> environment_;
    std::unordered_map<std::string, SymbolLocationInfo> symbolLocations_;
    std::string currentUri_;

    void processStatement(ast::ASTNode* node);
    void processClassNode(ast::ASTNode* node);
    void processInterfaceNode(ast::ASTNode* node);
    void processFunctionNode(ast::ASTNode* node);
    void processAnnotationDeclaration(const ast::nodes::annotations::AnnotationDeclarationNode& node);

    void registerMethods(const ast::nodes::classes::ClassNode& classNode,
                         runtimeTypes::klass::ClassDefinition& classDef);
    void registerFields(const ast::nodes::classes::ClassNode& classNode,
                        runtimeTypes::klass::ClassDefinition& classDef);
    void recordSymbol(const std::string& key, const errors::SourceLocation& location,
                      const std::string& owner);
};

} // namespace mtype::lsp
