#pragma once
#include "ParseException.hpp"
#include <string>

namespace errors
{
    class DuplicateDeclarationException : public ParseException
    {
    private:
        std::string duplicateName;
        std::string declarationType; // "class", "interface", or "function"
        std::string firstDeclarationType;
        SourceLocation firstDeclaration;
        SourceLocation secondDeclaration;

        static std::string formatMessage(
            const std::string& type,
            const std::string& name,
            const SourceLocation& first,
            const std::string& firstType)
        {
            return "Duplicate " + type + " declaration: '" + name +
                   "' has already been declared as " + withArticle(firstType) +
                   " at " + first.toString();
        }

    public:
        // `firstType` is what the first declaration is, when that is not
        // `type` too: a class and an interface may not share a name.
        explicit DuplicateDeclarationException(
            const std::string& type,
            const std::string& name,
            const SourceLocation& first,
            const SourceLocation& second,
            const std::string& firstType = "")
            : ParseException(formatMessage(type, name, first, firstType.empty() ? type : firstType), second),
              duplicateName(name),
              declarationType(type),
              firstDeclarationType(firstType.empty() ? type : firstType),
              firstDeclaration(first),
              secondDeclaration(second)
        {
        }

        // "an interface", "a class"
        static std::string withArticle(const std::string& type)
        {
            return ((type == "interface" || type == "annotation") ? "an " : "a ") + type;
        }

        // Getters for additional context
        const std::string& getDuplicateName() const { return duplicateName; }
        const std::string& getDeclarationType() const { return declarationType; }
        const std::string& getFirstDeclarationType() const { return firstDeclarationType; }
        const SourceLocation& getFirstDeclaration() const { return firstDeclaration; }
        const SourceLocation& getSecondDeclaration() const { return secondDeclaration; }
    };
}
