#include "DependencyResolver.hpp"
#include <algorithm>
#include <cstddef>
#include <exception>
#include <iterator>
#include <stdexcept>
#include <utility>

namespace packagemanager
{
    class DependencyResolver::Walk
    {
    public:
        Walk(DependencyResolver& resolver, const Resolution::Requests& before)
            : resolver(resolver), before(before)
        {
        }

        void visit(const std::string& name, PackageRequest request)
        {
            requireNoCircle(name);
            const SemVerRange range = request.range;
            result.requests[name].push_back(std::move(request));
            if (result.packages.count(name)) return;

            const ResolvedPackage package = resolver.take(name, resolver.choose(name, range, before));
            result.packages[name] = package;
            path.push_back(name);
            for (const auto& [needed, neededRange] : package.dependencies)
            {
                visit(needed, {name, rangeOf(package, needed, neededRange)});
            }
            path.pop_back();
        }

        Resolution result;

    private:
        DependencyResolver& resolver;
        const Resolution::Requests& before;
        std::vector<std::string> path;

        // An error in the manifest of the package is told as its.
        static SemVerRange rangeOf(const ResolvedPackage& package, const std::string& needed, const std::string& range)
        {
            try
            {
                return SemVerRange::parse(range);
            }
            catch (const std::exception& e)
            {
                throw std::runtime_error("Package '" + package.name + "' " + package.version + " needs '" + needed +
                                         "': " + e.what());
            }
        }

        void requireNoCircle(const std::string& name) const
        {
            if (std::find(path.begin(), path.end(), name) == path.end()) return;
            std::string chain;
            for (const auto& package : path) chain += package + " -> ";
            throw std::runtime_error("Circular dependency detected: " + chain + name);
        }
    };

    DependencyResolver::DependencyResolver(PackageRegistry& registry)
        : registry(registry)
    {
    }

    ResolvedPackages DependencyResolver::resolve(const std::vector<PackageDependency>& directDeps, const Lockfile& locked)
    {
        // Register git sources from dependencies before resolving
        for (const auto& dep : directDeps)
        {
            if (!dep.source.empty()) registry.registerGitSource(dep.name, dep.source);
        }

        kept = locked;
        while (true)
        {
            Resolution resolution = settle(directDeps);
            const auto conflict = resolution.conflict();
            if (!conflict) return std::move(resolution.packages);
            if (kept.packages.empty())
            {
                throw std::runtime_error("Version conflict for package '" + *conflict + "':" +
                                         resolution.describeRequests(*conflict));
            }
            const auto causes = causesOf(*conflict, resolution);
            for (const auto& name : causes) kept.packages.erase(name);
            if (causes.empty()) kept.packages.clear();
        }
    }

    Resolution DependencyResolver::settle(const std::vector<PackageDependency>& directDeps)
    {
        const auto walkAfter = [&](const Resolution::Requests& before) {
            Walk walk(*this, before);
            for (const auto& dep : directDeps) walk.visit(dep.name, {"", SemVerRange::parse(dep.versionRange)});
            return std::move(walk.result);
        };

        Resolution resolution = walkAfter({});
        if (!resolution.conflict()) return resolution;
        // A walk settles at least the packages that only settled ones ask for.
        for (std::size_t round = 0; round <= resolution.packages.size(); ++round)
        {
            Resolution next = walkAfter(resolution.requests);
            if (next.hasVersionsOf(resolution)) break;
            if (next.conflict() && !resolution.conflict()) break;
            resolution = std::move(next);
        }
        return resolution;
    }

    SemVer DependencyResolver::choose(const std::string& name, const SemVerRange& range,
                                      const Resolution::Requests& before)
    {
        std::vector<PackageRequest> requests;
        if (const auto known = before.find(name); known != before.end()) requests = known->second;
        const auto locked = keptVersion(name);
        if (locked && range.satisfiedBy(*locked) && allSatisfiedBy(requests, *locked)) return *locked;

        const auto versions = registry.getAvailableVersionsWithFetch(name);
        if (versions.empty()) throw std::runtime_error("Package not found in registry: " + name);
        std::vector<SemVer> fitting;
        std::copy_if(versions.begin(), versions.end(), std::back_inserter(fitting), [&](const SemVer& version) {
            return range.satisfiedBy(version) && allSatisfiedBy(requests, version);
        });
        if (!fitting.empty()) return findBestMatch(fitting, range);

        // Some of the ranges were asked by a version that is not taken any
        // more, or there is a conflict: the next walk will tell.
        if (locked && range.satisfiedBy(*locked)) return *locked;
        if (std::none_of(versions.begin(), versions.end(), [&](const SemVer& version) { return range.satisfiedBy(version); }))
        {
            throw std::runtime_error("No version of package '" + name + "' satisfies range: " + range.toString());
        }
        return findBestMatch(versions, range);
    }

    ResolvedPackage DependencyResolver::take(const std::string& name, const SemVer& version)
    {
        ResolvedPackage package;
        package.name = name;
        package.version = version.toString();
        package.registryPath = registry.getPackagePath(name, package.version);
        const bool isLocked = keptVersion(name) == version;
        try
        {
            // Clones from git if needed
            registry.ensureCached(name, package.version);
        }
        catch (const std::exception& e)
        {
            if (!isLocked) throw;
            throw std::runtime_error(std::string(e.what()) + "\nThe lockfile has this version. "
                                     "Pass --force-resolve to re-resolve and rewrite the lockfile.");
        }
        package.dependencies = isLocked
            ? kept.packages.at(name).dependencies : registry.getManifest(name, package.version).dependencies;
        return package;
    }

    std::optional<SemVer> DependencyResolver::keptVersion(const std::string& name) const
    {
        const auto locked = kept.packages.find(name);
        if (locked == kept.packages.end()) return std::nullopt;
        try
        {
            return SemVer::parse(locked->second.version);
        }
        catch (const std::exception&)
        {
            return std::nullopt;
        }
    }

    bool DependencyResolver::isKept(const std::string& name, const Resolution& resolution) const
    {
        return !name.empty() && keptVersion(name) == SemVer::parse(resolution.packages.at(name).version);
    }

    std::set<std::string> DependencyResolver::causesOf(const std::string& conflict, const Resolution& resolution)
    {
        // First those that ask for what the packages that cannot stay as they
        // are do not take.
        std::vector<PackageRequest> fixed;
        std::vector<PackageRequest> movable;
        for (const auto& request : resolution.requests.at(conflict))
        {
            (isKept(request.by, resolution) ? movable : fixed).push_back(request);
        }
        const auto versions = registry.getAvailableVersionsWithFetch(conflict);
        std::set<std::string> causes;
        for (const auto& request : movable)
        {
            const bool fits = std::any_of(versions.begin(), versions.end(), [&](const SemVer& version) {
                return request.range.satisfiedBy(version) && allSatisfiedBy(fixed, version);
            });
            if (!fits) causes.insert(request.by);
        }
        return causes.empty() ? nearestKept(conflict, resolution) : causes;
    }

    std::set<std::string> DependencyResolver::nearestKept(const std::string& conflict,
                                                          const Resolution& resolution) const
    {
        std::set<std::string> seen;
        std::set<std::string> level{conflict};
        while (!level.empty())
        {
            std::set<std::string> asking;
            for (const auto& name : level)
            {
                for (const auto& request : resolution.requests.at(name))
                {
                    if (!request.by.empty() && seen.insert(request.by).second) asking.insert(request.by);
                }
            }
            std::set<std::string> found;
            std::copy_if(asking.begin(), asking.end(), std::inserter(found, found.end()),
                         [&](const std::string& name) { return isKept(name, resolution); });
            if (!found.empty()) return found;
            level = std::move(asking);
        }
        return {};
    }
}
