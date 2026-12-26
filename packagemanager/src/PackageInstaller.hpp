#pragma once
#include "DependencyResolver.hpp"
#include "PackageRegistry.hpp"
#include "Lockfile.hpp"
#include "MtModulesManager.hpp"
#include <string>
#include <functional>
#include <optional>
#include <unordered_map>
#include <vector>

namespace packagemanager
{
    struct InstallResult
    {
        bool success = true;
        size_t installed = 0;
        size_t upToDate = 0;
        size_t removed = 0;
        std::vector<std::string> errors;
    };

    using ResolvedPackages = std::unordered_map<std::string, ResolvedPackage>;

    using InstallProgressCallback = std::function<void(const std::string& message)>;

    class PackageInstaller
    {
    public:
        PackageInstaller(const std::string& projectRoot,
                         const std::string& registryRoot);

        void setProgressCallback(InstallProgressCallback callback);

        // When set, install() ignores any existing lockfile (bypassing
        // integrity verification) and re-resolves dependencies from scratch,
        // rewriting the lockfile with fresh hashes and copying every package
        // again.
        void setForceResolve(bool value);

        // Install all dependencies declared in the given list, and remove
        // what is installed but not needed by any of them
        InstallResult install(const std::vector<PackageDependency>& dependencies);

        // Add a package, or change the one of its name: resolve, install,
        // return updated dependency list. Without a source it keeps its own.
        // Resolves every package again: the lock file would answer with the
        // version that is there
        InstallResult addPackage(const PackageDependency& package,
                                 std::vector<PackageDependency>& dependencies);

        // Remove a package and return updated dependency list. Its files stay
        // when another package needs them
        InstallResult removePackage(const std::string& name,
                                    std::vector<PackageDependency>& dependencies);

    private:
        std::string projectRoot;
        PackageRegistry registry;
        MtModulesManager modulesManager;
        InstallProgressCallback progressCallback;
        bool forceResolve = false;

        void reportProgress(const std::string& message);

        // The steps of install().
        std::optional<Lockfile> usableLockfile(const std::vector<PackageDependency>& dependencies);
        InstallResult installFrom(const std::optional<Lockfile>& lockfile,
                                  const std::vector<PackageDependency>& dependencies);
        ResolvedPackages resolveFrom(const Lockfile& lockfile);
        ResolvedPackages resolveAnew(const std::vector<PackageDependency>& dependencies);
        void installPackages(const ResolvedPackages& resolved, InstallResult& result);
        void removeOthers(const ResolvedPackages& resolved, InstallResult& result);
        void writeLockfile(const ResolvedPackages& resolved);

        void copyPackageToModules(const ResolvedPackage& pkg);

        std::string getLockfilePath() const;
    };
}
