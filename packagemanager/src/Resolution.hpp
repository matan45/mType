#pragma once
#include "SemVerRange.hpp"
#include <map>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

namespace packagemanager
{
    struct ResolvedPackage
    {
        std::string name;
        std::string version;
        std::string registryPath;
        std::unordered_map<std::string, std::string> dependencies;
    };

    using ResolvedPackages = std::unordered_map<std::string, ResolvedPackage>;

    struct PackageRequest
    {
        std::string by;  // the package that asks, empty for the project
        SemVerRange range;
    };

    // One version of every package that a project needs, and who asks for it.
    struct Resolution
    {
        using Requests = std::map<std::string, std::vector<PackageRequest>>;

        ResolvedPackages packages;
        Requests requests;

        // The first package whose version is not in every range that asks for it.
        std::optional<std::string> conflict() const;

        // Who asks for which versions of the package, for an error message.
        std::string describeRequests(const std::string& package) const;

        bool hasVersionsOf(const Resolution& other) const;
    };

    bool allSatisfiedBy(const std::vector<PackageRequest>& requests, const SemVer& version);
}
