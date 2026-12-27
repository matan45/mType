#pragma once
#include "DependencyResolver.hpp"
#include "PackageRegistry.hpp"
#include "Lockfile.hpp"
#include "MtModulesManager.hpp"
#include <string>
#include <functional>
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
        // what is installed but not needed by any of them. A locked version
        // stays while every range that asks for the package takes it
        InstallResult install(const std::vector<PackageDependency>& dependencies);

        // Add a package, or change the one of its name: resolve, install,
        // return updated dependency list. Without a source it keeps its own.
        // This package gets the newest version that fits, the others keep
        // their locked ones as install() does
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

        // install(), but the package named `lookedUp` does not keep its locked version.
        InstallResult installAll(const std::vector<PackageDependency>& dependencies, const std::string& lookedUp);
        // Empty when there is none to go by.
        Lockfile previousLockfile();
        void installPackages(const ResolvedPackages& resolved, const Lockfile& previous, const Lockfile& now,
                             InstallResult& result);
        void removeOthers(const ResolvedPackages& resolved, InstallResult& result);

        void copyPackageToModules(const ResolvedPackage& pkg);

        std::string getLockfilePath() const;
    };
}
