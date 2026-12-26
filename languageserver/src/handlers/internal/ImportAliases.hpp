#pragma once

#include "../../imports/ImportStatements.hpp"

#include <string>
#include <unordered_map>
#include <vector>

namespace mtype::lsp { struct Document; }

namespace mtype::lsp::internal
{
    // MYT-756 — the names that the imports of a document give to what they
    // list: `Sh` in `import { Shape as Sh } ...`. Read once, for many names.
    class ImportAliases
    {
    public:
        explicit ImportAliases(const std::vector<imports::ImportStatement>& imports);
        explicit ImportAliases(const Document& doc);

        // `Shape` for `Sh`; any other name comes back unchanged.
        std::string declaredName(const std::string& name) const;
        bool has(const std::string& name) const { return declared_.count(name) > 0; }

    private:
        std::unordered_map<std::string, std::string> declared_;  // by alias
    };
}
