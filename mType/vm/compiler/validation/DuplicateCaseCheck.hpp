#pragma once

#include <functional>
#include <optional>
#include <string>
#include <unordered_map>
#include "../../../ast/ASTNode.hpp"
#include "../../../ast/NodeClassesDeclaration.hpp"

namespace vm::compiler::validation
{
    /**
     * Two case labels with one value, or two `default` parts, in a switch or a
     * match: the second can never be meant, so it is an error there.
     *
     * Only literals (and `null`) are compared: the value of a final variable or
     * a static field is not known here. An int and a float label with one value
     * are equal, as in `==`. Type patterns are not looked at.
     *
     * The compiler checks each statement it compiles; the language server runs
     * the same check over a document.
     */
    class DuplicateCaseCheck
    {
    public:
        using Report = std::function<void(const std::string& message, const ast::SourceLocation& location)>;

        explicit DuplicateCaseCheck(Report report);

        // Every switch and match in `node`, not in the files it imports.
        void checkAll(ast::ASTNode* node);
        void check(const ast::SwitchNode& node);
        void check(const ast::MatchNode& node);

        // Throws a TypeException for the first duplicate.
        static void requireDistinct(const ast::SwitchNode& node);
        static void requireDistinct(const ast::MatchNode& node);

    private:
        // What one statement has so far.
        struct Seen
        {
            std::unordered_map<std::string, ast::SourceLocation> labels;
            std::optional<ast::SourceLocation> defaultPart;
        };

        Report report;

        void addLabel(Seen& seen, const std::optional<std::string>& value, const ast::SourceLocation& location);
        void addDefault(Seen& seen, const ast::SourceLocation& location);
    };
}
