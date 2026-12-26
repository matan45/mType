#include "PackageInstaller.hpp"
#include "PackageName.hpp"
#include "Sha256.hpp"
#include <algorithm>
#include <filesystem>
#include <iostream>
#include <utility>

namespace packagemanager
{
    namespace fs = std::filesystem;

    namespace
    {
        // The part of `lockfile` that answers for `dependencies`: them, and
        // what they need. Nothing when it lacks one of them, or has a version
        // that is not in the range asked for.
        std::optional<Lockfile> partNeededBy(const std::vector<PackageDependency>& dependencies,
                                             const Lockfile& lockfile)
        {
            std::vector<std::pair<std::string, std::string>> asked;
            for (const auto& dep : dependencies) asked.emplace_back(dep.name, dep.versionRange);

            Lockfile needed;
            needed.version = lockfile.version;
            while (!asked.empty())
            {
                const auto [name, range] = asked.back();
                asked.pop_back();
                const auto locked = lockfile.packages.find(name);
                if (locked == lockfile.packages.end() ||
                    !SemVerRange::parse(range).satisfiedBy(SemVer::parse(locked->second.version)))
                {
                    return std::nullopt;
                }
                if (!needed.packages.insert(*locked).second) continue;
                asked.insert(asked.end(), locked->second.dependencies.begin(), locked->second.dependencies.end());
            }
            return needed;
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

    std::optional<Lockfile> PackageInstaller::usableLockfile(const std::vector<PackageDependency>& dependencies)
    {
        const std::string path = getLockfilePath();
        if (!fs::exists(path)) return std::nullopt;
        if (forceResolve)
        {
            reportProgress("Ignoring lockfile (--force-resolve)");
            return std::nullopt;
        }
        try
        {
            return partNeededBy(dependencies, Lockfile::loadFromFile(path));
        }
        catch (const std::exception&)
        {
            return std::nullopt;
        }
    }

    ResolvedPackages PackageInstaller::resolveFrom(const Lockfile& lockfile)
    {
        reportProgress("Using lockfile for version resolution");
        ResolvedPackages resolved;
        for (const auto& [name, locked] : lockfile.packages)
        {
            // Ensure locked version is cached (fetches from git if needed)
            registry.ensureCached(name, locked.version);

            ResolvedPackage pkg;
            pkg.name = name;
            pkg.version = locked.version;
            pkg.registryPath = registry.getPackagePath(name, locked.version);
            pkg.dependencies = locked.dependencies;
            resolved[name] = pkg;
        }

        // Verify the on-disk registry contents still match the
        // integrity hashes recorded in the lockfile.
        for (const auto& [name, pkg] : resolved)
        {
            const auto& locked = lockfile.packages.at(name);
            if (locked.integrity.empty())
            {
                continue;  // Older lockfiles may pre-date integrity recording.
            }
            std::string actual = "sha256-" + Sha256::hashDirectory(pkg.registryPath);
            if (actual != locked.integrity)
            {
                throw std::runtime_error(
                    "Integrity mismatch for " + name + "@" + pkg.version + "\n"
                    "  expected: " + locked.integrity + "\n"
                    "  actual:   " + actual + "\n"
                    "Pass --force-resolve to re-resolve and rewrite the lockfile.");
            }
        }
        return resolved;
    }

    ResolvedPackages PackageInstaller::resolveAnew(const std::vector<PackageDependency>& dependencies)
    {
        reportProgress("Resolving dependencies...");
        return DependencyResolver(registry).resolve(dependencies);
    }

    void PackageInstaller::installPackages(const ResolvedPackages& resolved, InstallResult& result)
    {
        for (const auto& [name, pkg] : resolved)
        {
            bool hasInstalledPackage = modulesManager.isInstalled(name);
            auto installedManifest = modulesManager.getInstalledManifest(name);
            // The same version may have other files now: that is what forces.
            bool isCurrent = !forceResolve && installedManifest
                && installedManifest->name == name
                && installedManifest->version == pkg.version;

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

    void PackageInstaller::writeLockfile(const ResolvedPackages& resolved)
    {
        Lockfile newLockfile;
        for (const auto& [name, pkg] : resolved)
        {
            LockedPackage locked;
            locked.name = name;
            locked.version = pkg.version;
            locked.resolved = "file://" + pkg.registryPath;
            locked.integrity = "sha256-" + Sha256::hashDirectory(pkg.registryPath);
            locked.dependencies = pkg.dependencies;
            newLockfile.packages[name] = locked;
        }
        newLockfile.saveToFile(getLockfilePath());
        reportProgress("Lockfile written: mtproj.lock");
    }

    InstallResult PackageInstaller::install(const std::vector<PackageDependency>& dependencies)
    {
        return installFrom(usableLockfile(dependencies), dependencies);
    }

    InstallResult PackageInstaller::installFrom(const std::optional<Lockfile>& lockfile,
                                                const std::vector<PackageDependency>& dependencies)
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
            // Register git sources so ensureCached can fetch if needed
            for (const auto& dep : dependencies)
            {
                if (!dep.source.empty())
                {
                    registry.registerGitSource(dep.name, dep.source);
                }
            }

            const ResolvedPackages resolved = lockfile ? resolveFrom(*lockfile) : resolveAnew(dependencies);

            fs::create_directories(fs::path(projectRoot) / "mt_modules");
            installPackages(resolved, result);
            removeOthers(resolved, result);
            writeLockfile(resolved);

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
        return installFrom(std::nullopt, dependencies);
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
