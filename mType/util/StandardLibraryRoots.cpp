#include "StandardLibraryRoots.hpp"

#include <algorithm>
#include <system_error>

namespace util
{
    namespace fs = std::filesystem;

    namespace
    {
        // The deepest library file is <root>/net/exceptions/X.mt.
        constexpr int MAX_LIBRARY_DEPTH = 3;

        void addRoot(std::vector<StandardLibraryRoot>& roots, const fs::path& directory)
        {
            auto root = standardLibraryIn(directory);
            if (!root) return;
            const bool known = std::any_of(roots.begin(), roots.end(), [&root](const StandardLibraryRoot& other)
            {
                return other.classFile == root->classFile;
            });
            if (!known) roots.push_back(std::move(*root));
        }

        void addRootsAbove(std::vector<StandardLibraryRoot>& roots, const std::string& file)
        {
            fs::path directory = fs::path(file).parent_path();
            for (int depth = 0; depth < MAX_LIBRARY_DEPTH && !directory.empty(); ++depth)
            {
                addRoot(roots, directory);
                directory = directory.parent_path();
            }
        }
    }

    std::optional<StandardLibraryRoot> standardLibraryIn(const fs::path& directory)
    {
        for (const char* layout : {"reflect/Class.mt", "core/reflect/Class.mt"})
        {
            std::error_code ec;
            const fs::path classFile = directory / layout;
            if (!fs::is_regular_file(classFile, ec)) continue;
            const fs::path canonical = fs::canonical(classFile, ec);
            if (ec) continue;
            return StandardLibraryRoot{directory.string(), canonical.string()};
        }
        return std::nullopt;
    }

    bool isStandardLibraryFile(const std::string& file)
    {
        std::vector<StandardLibraryRoot> roots;
        addRootsAbove(roots, file);
        return !roots.empty();
    }

    std::vector<StandardLibraryRoot> StandardLibrarySearch::roots() const
    {
        std::vector<StandardLibraryRoot> found;
        for (const auto& file : usedFiles) addRootsAbove(found, file);
        for (const auto& path : searchPaths) addRoot(found, path);
        for (const auto& path : aliasTargets) addRoot(found, path);
        if (locations.environment) addRoot(found, *locations.environment);
        if (locations.besideExecutable) addRoot(found, *locations.besideExecutable);
        return found;
    }

    std::optional<std::string> StandardLibrarySearch::classFileNear(const std::string& fromFile)
    {
        std::error_code ec;
        fs::path directory = fs::absolute(fromFile, ec).parent_path();
        while (!ec && !directory.empty())
        {
            for (const fs::path& candidate : {directory, directory / "lib"})
            {
                if (auto root = standardLibraryIn(candidate)) return root->classFile;
            }
            const fs::path parent = directory.parent_path();
            if (parent == directory) break;
            directory = parent;
        }
        return std::nullopt;
    }

    bool StandardLibrarySearch::mayImport(const std::string& file) const
    {
        if (projectRoot.empty()) return true;
        std::error_code ec;
        const fs::path relative = fs::relative(file, projectRoot, ec);
        return !ec && !relative.empty() && *relative.begin() != "..";
    }
}
