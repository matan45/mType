#include "PackageInstaller.hpp"
#include "PackageName.hpp"
#include "Sha256.hpp"
#include <algorithm>
#include <filesystem>
#include <stdexcept>
#include <utility>

namespace packagemanager
{
    namespace fs = std::filesystem;

    namespace
    {
        // What the registry has for the packages now.
        Lockfile lockfileOf(const ResolvedPackages& resolved)
        {
            Lockfile lockfile;
            for (const auto& [name, pkg] : resolved)
            {
                LockedPackage locked;
                locked.name = name;
                locked.version = pkg.version;
                locked.resolved = "file://" + pkg.registryPath;
                locked.integrity = "sha256-" + Sha256::hashDirectory(pkg.registryPath);
                locked.dependencies = pkg.dependencies;
                lockfile.packages[name] = locked;
            }
            return lockfile;
        }

        // The entry of `previous` for the version of `locked`, when it has other files.
        const LockedPackage* changedSince(const Lockfile& previous, const LockedPackage& locked)
        {
            const auto before = previous.packages.find(locked.name);
            if (before == previous.packages.end() || before->second.version != locked.version) return nullptr;
            // Older lockfiles may pre-date integrity recording.
            const std::string& integrity = before->second.integrity;
            return integrity.empty() || integrity == locked.integrity ? nullptr : &before->second;
        }

        void requireSameFiles(const Lockfile& kept, const Lockfile& now)
        {
            for (const auto& [name, locked] : now.packages)
            {
                const LockedPackage* before = changedSince(kept, locked);
                if (!before) continue;
                throw std::runtime_error(
                    "Integrity mismatch for " + name + "@" + locked.version + "\n"
                    "  expected: " + before->integrity + "\n"
                    "  actual:   " + locked.integrity + "\n"
                    "Pass --force-resolve to re-resolve and rewrite the lockfile.");
            }
        }
    }

    PackageInstaller::PackageInstaller(const std::string& projectRoot,
                                       const std::string& registryRoot)
        : projectRoot(projectRoot)
        , registry(registryRoot)
        , modulesManager(projectRoot)
    {
    }

    void PackageInstaller::setProgressCallback(InstallProgressCallback callback)
    {
        progressCallback = std::move(callback);
    }

    void PackageInstaller::setForceResolve(bool value)
    {
        forceResolve = value;
    }

    void PackageInstaller::reportProgress(const std::string& message)
    {
        if (progressCallback)
        {
            progressCallback(message);
        }
    }

    std::string PackageInstaller::getLockfilePath() const
    {
        return (fs::path(projectRoot) / "mtproj.lock").string();
    }

    Lockfile PackageInstaller::previousLockfile()
    {
        const std::string path = getLockfilePath();
        if (!fs::exists(path)) return {};
        if (forceResolve)
        {
            reportProgress("Ignoring lockfile (--force-resolve)");
            return {};
        }
        try
        {
            return Lockfile::loadFromFile(path);
        }
        catch (const std::exception&)
        {
            return {};
        }
    }

    void PackageInstaller::installPackages(const ResolvedPackages& resolved, const Lockfile& previous,
                                           const Lockfile& now, InstallResult& result)
    {
        for (const auto& [name, pkg] : resolved)
        {
            bool hasInstalledPackage = modulesManager.isInstalled(name);
            auto installedManifest = modulesManager.getInstalledManifest(name);
            // The same version may have other files now: they are copied when
            // that is known from the lock file, or by force.
            bool isCurrent = !forceResolve && installedManifest
                && installedManifest->name == name
                && installedManifest->version == pkg.version
                && !changedSince(previous, now.packages.at(name));

            if (isCurrent)
            {
                reportProgress("  Up to date: " + name + "@" + pkg.version);
                ++result.upToDate;
            }
            else
            {
                reportProgress(std::string(hasInstalledPackage ? "  Updating: " : "  Installing: ")
                    + name + "@" + pkg.version);
                copyPackageToModules(pkg);
                ++result.installed;
            }
        }
    }

    void PackageInstaller::removeOthers(const ResolvedPackages& resolved, InstallResult& result)
    {
        for (const auto& pkgName : modulesManager.getInstalledPackages())
        {
            if (resolved.find(pkgName) == resolved.end())
            {
                reportProgress("  Removing: " + pkgName);
                modulesManager.removePackage(pkgName);
                ++result.removed;
            }
        }
    }

    InstallResult PackageInstaller::install(const std::vector<PackageDependency>& dependencies)
    {
        return installAll(dependencies, "");
    }

    InstallResult PackageInstaller::installAll(const std::vector<PackageDependency>& dependencies,
                                               const std::string& lookedUp)
    {
        InstallResult result;

        // Without a lock file mtpm has installed nothing here: a package that
        // is in mt_modules all the same is not its to remove.
        if (dependencies.empty() && !fs::exists(getLockfilePath()))
        {
            reportProgress("No dependencies to install");
            return result;
        }

        try
        {
            const Lockfile previous = previousLockfile();
            Lockfile kept = previous;
            kept.packages.erase(lookedUp);
            reportProgress(kept.packages.empty() ? "Resolving dependencies..." : "Using lockfile for version resolution");

            const ResolvedPackages resolved = DependencyResolver(registry).resolve(dependencies, kept);
            const Lockfile lockfile = lockfileOf(resolved);
            requireSameFiles(kept, lockfile);

            fs::create_directories(fs::path(projectRoot) / "mt_modules");
            installPackages(resolved, previous, lockfile, result);
            removeOthers(resolved, result);
            lockfile.saveToFile(getLockfilePath());
            reportProgress("Lockfile written: mtproj.lock");

            // Note: bytecode (.mtcLib) compilation is intentionally NOT run
            // here. mType's build path treats packages with mt_modules source
            // as source-level deps and resolves them via aliases — see
            // ProjectBuilder::compileToProgram.
        }
        catch (const std::exception& e)
        {
            result.success = false;
            result.errors.push_back(e.what());
        }

        return result;
    }

    InstallResult PackageInstaller::addPackage(const PackageDependency& package,
                                                std::vector<PackageDependency>& dependencies)
    {
        const auto isPackage = [&package](const PackageDependency& dep) { return dep.name == package.name; };
        const auto listed = std::find_if(dependencies.begin(), dependencies.end(), isPackage);
        if (listed == dependencies.end())
        {
            dependencies.push_back(package);
        }
        else
        {
            listed->versionRange = package.versionRange;
            if (!package.source.empty()) listed->source = package.source;
            dependencies.erase(std::remove_if(listed + 1, dependencies.end(), isPackage), dependencies.end());
        }
        return installAll(dependencies, package.name);
    }

    InstallResult PackageInstaller::removePackage(const std::string& name,
                                                   std::vector<PackageDependency>& dependencies)
    {
        // Remove from dependency list
        dependencies.erase(
            std::remove_if(dependencies.begin(), dependencies.end(),
                [&name](const PackageDependency& dep) { return dep.name == name; }),
            dependencies.end());

        // Takes away what nothing else needs, this package and the ones it needed
        auto result = install(dependencies);
        if (!result.success || !modulesManager.isInstalled(name)) return result;

        if (dependencies.empty())
        {
            // There was no lock file to tell what mtpm had installed.
            reportProgress("  Removing: " + name);
            modulesManager.removePackage(name);
            ++result.removed;
        }
        else
        {
            reportProgress("  Still installed, another package needs it: " + name);
        }
        return result;
    }

    void PackageInstaller::copyPackageToModules(const ResolvedPackage& pkg)
    {
        validatePackageName(pkg.name);
        fs::path source = fs::path(pkg.registryPath);
        fs::path dest = fs::path(projectRoot) / "mt_modules" / ("@" + pkg.name);

        if (fs::exists(dest))
        {
            fs::remove_all(dest);
        }

        fs::create_directories(dest);
        fs::copy(source, dest, fs::copy_options::recursive | fs::copy_options::overwrite_existing);
    }
}
