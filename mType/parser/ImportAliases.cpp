#include "ImportAliases.hpp"
#include "../errors/ParseException.hpp"

namespace parser
{
    void ImportAliases::add(const std::string& name, const std::string& symbol, const std::string& library,
                            const errors::SourceLocation& location)
    {
        if (mode == ImportAliasMode::AsWritten)
        {
            return;
        }

        const auto [known, isNew] = symbolOf.emplace(name, symbol);
        if (!isNew && known->second != symbol)
        {
            throw errors::ParseException(
                "'" + name + "' already names the imported '" + known->second + "'; import '" + symbol +
                "' under another alias", location);
        }
        if (library.empty())
        {
            return;
        }
        const auto [from, isFirst] = libraryOf.emplace(symbol, library);
        if (!isFirst && from->second != library && name != symbol)
        {
            throw errors::ParseException(
                "'" + symbol + "' is already imported from library '" + from->second + "'. A program holds one "
                "definition of a name, so an alias cannot add the one of library '" + library + "'", location);
        }
    }

    std::string ImportAliases::resolve(std::string_view name) const
    {
        std::string written(name);
        const auto it = symbolOf.find(written);
        return it != symbolOf.end() ? it->second : written;
    }

    void ImportAliases::requireNotAlias(const std::string& declaredName,
                                        const errors::SourceLocation& location) const
    {
        const auto it = symbolOf.find(declaredName);
        if (it != symbolOf.end() && it->second != declaredName)
        {
            throw errors::ParseException(
                "'" + declaredName + "' is the import alias of '" + it->second +
                "' in this file; use another name", location);
        }
    }
}
