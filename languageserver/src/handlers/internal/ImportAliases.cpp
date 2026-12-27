#include "ImportAliases.hpp"

#include "../../DocumentManager.hpp"

namespace mtype::lsp::internal
{
    ImportAliases::ImportAliases(const std::vector<imports::ImportStatement>& imports)
    {
        for (const auto& import : imports) {
            for (const auto& listed : import.names) {
                if (!listed.alias.empty()) declared_.emplace(listed.alias, listed.name);
            }
        }
    }

    ImportAliases::ImportAliases(const Document& doc) : ImportAliases(imports::scanImports(doc.tokens, doc.content)) {}

    std::string ImportAliases::declaredName(const std::string& name) const
    {
        const auto it = declared_.find(name);
        return it != declared_.end() ? it->second : name;
    }
}
