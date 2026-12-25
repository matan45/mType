#include "PackageLinker.hpp"
#include <algorithm>
#include <filesystem>
#include <iostream>
#include <unordered_map>
#include <utility>
#include "../analysis/LibraryCodeDifferences.hpp"
#include "../diagnostics/DiagnosticBuilder.hpp"
#include "../diagnostics/DiagnosticList.hpp"
#include "../diagnostics/ErrorCodeRegistry.hpp"
#include "../services/LoadedOrigins.hpp"
#include "Lockfile.hpp"
#include "MtModulesManager.hpp"
#include "mtclib/LibraryLinker.hpp"
#include "mtclib/LibrarySymbolProvider.hpp"
#include "mtclib/ProgramLibraries.hpp"

namespace project
{
    namespace
    {
        // If the project has a lockfile, prefer its pinned versions over
        // declared ranges. Without this a .mtproj saying `^0.0.1` will
        // not find a versioned build at the exact installed version.
        void applyLockfilePins(const ProjectConfig& config, mtclib::LibraryLinker& linker)
        {
            const std::filesystem::path lockPath = std::filesystem::path(config.projectRoot) / "mtproj.lock";
            if (!std::filesystem::exists(lockPath)) return;
            try
            {
                auto lockfile = packagemanager::Lockfile::loadFromFile(lockPath.string());
                std::unordered_map<std::string, std::string> pins;
                for (const auto& [name, locked] : lockfile.packages)
                {
                    pins[name] = locked.version;
                }
                linker.setLockfileVersions(pins);
            }
            catch (const std::exception& e)
            {
                // A corrupt lockfile must not block the build, but
                // swallowing the error silently leaves users debugging
                // mystery "wrong version picked" issues. Log so the
                // failure is visible while still falling back to
                // declared ranges. std::bad_alloc / I/O errors will
                // also surface here — they're rare enough that the
                // log line is the right place to learn about them.
                std::cerr << "Warning: failed to load lockfile at '"
                          << lockPath.string() << "': " << e.what()
                          << ". Falling back to declared version ranges.\n";
            }
        }

        bool isInstalledAsSource(const ProjectConfig& config, const PackageDependency& package)
        {
            return packagemanager::MtModulesManager(config.projectRoot).isInstalled(package.name);
        }

        // A package may have been built again since another was compiled with it.
        void addRebuilt(const std::vector<mtclib::MtcLibProgram>& libraries, std::vector<diagnostics::Diagnostic>& warnings)
        {
            std::unordered_map<std::string, const mtclib::MtcLibProgram*> found;
            for (const auto& library : libraries) found.emplace(library.metadata.name, &library);
            for (const auto& library : libraries)
            {
                for (const auto& used : library.bytecodeProgram.getLibraries())
                {
                    const auto known = found.find(used.name);
                    if (known == found.end()) continue;
                    const std::string note = mtclib::ProgramLibraries::changedSince(
                        used, *known->second, "library '" + library.metadata.name + "'");
                    if (note.empty()) continue;
                    diagnostics::addNew(
                        warnings,
                        {diagnostics::DiagnosticBuilder(diagnostics::codes::RebuiltLibrary).withMessage(note).build()});
                }
            }
        }
    }

    std::vector<mtclib::MtcLibProgram> PackageLinker::find(const ProjectConfig& config)
    {
        ProjectConfig compiled = config;
        std::erase_if(compiled.dependencies.packages,
                      [&](const auto& package) { return isInstalledAsSource(config, package); });
        if (compiled.dependencies.packages.empty()) return {};

        mtclib::LibraryLinker linker(config.projectRoot);
        for (const auto& path : searchPaths(config)) linker.addSearchPath(path);
        applyLockfilePins(config, linker);
        return linker.linkDependencies(compiled);
    }

    void PackageLinker::registerSymbols(const std::vector<mtclib::MtcLibProgram>& libraries,
                                        const std::shared_ptr<environment::Environment>& environment,
                                        std::vector<diagnostics::Diagnostic>& warnings)
    {
        analysis::LibraryCodeDifferences differences;
        for (const auto& library : libraries)
        {
            mtclib::LibrarySymbolProvider::registerLibrarySymbols(library, environment);
            for (const auto& metadata : library.bytecodeProgram.getClasses())
            {
                differences.compare(*environment, metadata.name,
                    services::LoadedOrigins::ofClass(library.metadata.name, library.bytecodeProgram, metadata));
            }
        }
        diagnostics::addNew(warnings, differences.takeWarnings());
        addRebuilt(libraries, warnings);
    }

    std::vector<vm::bytecode::LibraryReference> PackageLinker::references(
        const std::vector<mtclib::MtcLibProgram>& libraries)
    {
        std::vector<vm::bytecode::LibraryReference> references;
        for (const auto& library : libraries)
        {
            references.push_back({library.metadata.name, library.metadata.version, library.metadata.sourceHash});
        }
        return references;
    }

    services::LibraryImports PackageLinker::imports(const ProjectConfig& config, const std::string& problem)
    {
        services::LibraryImports imports;
        imports.otherwise = problem.empty() ? util::notAPackageOf(config.name) : problem;
        for (const auto& package : config.dependencies.packages)
        {
            if (problem.empty() || isInstalledAsSource(config, package)) imports.names.insert(package.name);
        }
        return imports;
    }

    std::vector<std::string> PackageLinker::searchPaths(const ProjectConfig& config)
    {
        std::vector<std::string> paths;
        for (const auto& searchPath : config.imports.searchPaths)
        {
            paths.push_back((std::filesystem::path(config.projectRoot) / searchPath).string());
        }
        return paths;
    }
}
