#include "DiagnosticList.hpp"
#include <filesystem>
#include <string>
#include <system_error>
#include <unordered_set>
#include <utility>

namespace diagnostics
{
    namespace
    {
        // A file has one path in here, however it was named: as a project's
        // source, or by an import.
        std::string identityOf(const Diagnostic& diagnostic)
        {
            const auto& place = diagnostic.primarySpan.start;
            std::error_code failed;
            const auto file = std::filesystem::weakly_canonical(place.getFilename(), failed);
            return (failed ? place.getFilename() : file.generic_string()) + ":" + std::to_string(place.getLine()) +
                   ":" + std::to_string(place.getColumn()) + ":" + diagnostic.message;
        }
    }

    void addNew(std::vector<Diagnostic>& all, std::vector<Diagnostic> more)
    {
        if (more.empty()) return;
        std::unordered_set<std::string> known;
        for (const auto& diagnostic : all) known.insert(identityOf(diagnostic));
        for (auto& diagnostic : more)
        {
            if (known.insert(identityOf(diagnostic)).second) all.push_back(std::move(diagnostic));
        }
    }
}
