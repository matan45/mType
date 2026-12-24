#pragma once
#include <memory>
#include <string>
#include <unordered_map>
#include "../ast/ASTNode.hpp"

namespace services
{
    /**
     * The source files that a build has parsed. A build compiles each file of a
     * project with all it imports, so it needs most files many times.
     */
    class ParsedFiles
    {
    public:
        static std::unique_ptr<ast::ASTNode> parse(const std::string& path);

        // A tree for the caller alone: the optimizer passes and the compiler
        // write into the tree they are given.
        std::unique_ptr<ast::ASTNode> copyOf(const std::string& path);

    private:
        std::unordered_map<std::string, std::unique_ptr<ast::ASTNode>> files;
    };
}
