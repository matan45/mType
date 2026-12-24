#include "ParsedFiles.hpp"
#include "ImportManager.hpp"
#include "../lexer/Lexer.hpp"
#include "../parser/Parser.hpp"

namespace services
{
    std::unique_ptr<ast::ASTNode> ParsedFiles::parse(const std::string& path)
    {
        lexer::Lexer lexer(path);
        // Without an ImportManager: the caller resolves the imports.
        parser::Parser parser(lexer, nullptr);
        return parser.parseProgram();
    }

    std::unique_ptr<ast::ASTNode> ParsedFiles::copyOf(const std::string& path)
    {
        auto& file = files[path];
        if (!file) file = parse(path);
        return file->clone();
    }
}
