#pragma once
#include "../../../ast/ASTNode.hpp"
#include "../../../errors/SourceLocation.hpp"
#include <string>
#include <unordered_map>

namespace vm::compiler::registration
{
    /**
     * The declaration that registered each class and interface name, for both
     * registrars: a name seen again from the same node is a diamond import
     * (A imports B and C, both import D), from another node a redefinition.
     *
     * A compiler outlives the programs it compiles, and each program's AST is
     * freed after its compile. The nodes are therefore only compared, never
     * read (the location is kept here), and forgetNodes() drops them before
     * the next program, whose nodes may get the same addresses.
     */
    class TypeDeclarations
    {
    public:
        struct Declaration
        {
            std::string kind;  // "class" or "interface"
            const ast::ASTNode* node = nullptr;
            errors::SourceLocation location;
            std::string shape;  // an interface's ast::utils::InterfaceShape
        };

        // The first declaration of `name`; null when there is none yet.
        const Declaration* find(const std::string& name) const;
        void add(const std::string& name, Declaration declaration);
        void forgetNodes();

    private:
        std::unordered_map<std::string, Declaration> firstByName;
    };
}
