#pragma once
#include "Lockfile.hpp"
#include "PackageRegistry.hpp"
#include "Resolution.hpp"
#include <optional>
#include <set>
#include <string>
#include <vector>

namespace packagemanager
{
    struct PackageDependency
    {
        std::string name;
        std::string versionRange;
        std::string source;  // e.g. "github:user/repo", empty = local registry
    };

    class DependencyResolver
    {
    public:
        explicit DependencyResolver(PackageRegistry& registry);

        // One version for each package that is needed. A locked version stays
        // while every range that asks for the package takes it; when no
        // version fits them all, the locked packages that ask for it are
        // looked up again too. The others get the highest version that fits.
        ResolvedPackages resolve(const std::vector<PackageDependency>& directDeps, const Lockfile& locked = {});

    private:
        PackageRegistry& registry;
        // During resolve(): the locked versions that nothing speaks against yet.
        Lockfile kept;

        Resolution settle(const std::vector<PackageDependency>& directDeps);

        // One walk from the project to everything it needs. The ranges of the
        // walk before tell what is asked for later in this one.
        class Walk;

        SemVer choose(const std::string& name, const SemVerRange& range, const Resolution::Requests& before);
        ResolvedPackage take(const std::string& name, const SemVer& version);

        // The version the lock file has, when it is a version.
        std::optional<SemVer> keptVersion(const std::string& name) const;
        bool isKept(const std::string& name, const Resolution& resolution) const;

        // The locked packages to look up again because of a conflict.
        std::set<std::string> causesOf(const std::string& conflict, const Resolution& resolution);
        std::set<std::string> nearestKept(const std::string& conflict, const Resolution& resolution) const;
    };
}
