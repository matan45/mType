#include "Resolution.hpp"
#include <algorithm>

namespace packagemanager
{
    bool allSatisfiedBy(const std::vector<PackageRequest>& requests, const SemVer& version)
    {
        return std::all_of(requests.begin(), requests.end(), [&version](const PackageRequest& request) {
            return request.range.satisfiedBy(version);
        });
    }

    std::optional<std::string> Resolution::conflict() const
    {
        for (const auto& [name, asked] : requests)
        {
            if (!allSatisfiedBy(asked, SemVer::parse(packages.at(name).version))) return name;
        }
        return std::nullopt;
    }

    std::string Resolution::describeRequests(const std::string& package) const
    {
        std::string text;
        for (const auto& request : requests.at(package))
        {
            text += "\n  " + (request.by.empty() ? "the project" : request.by + " " + packages.at(request.by).version) +
                    " asks for " + request.range.toString();
        }
        return text;
    }

    bool Resolution::hasVersionsOf(const Resolution& other) const
    {
        return packages.size() == other.packages.size() &&
            std::all_of(packages.begin(), packages.end(), [&other](const auto& entry) {
                const auto found = other.packages.find(entry.first);
                return found != other.packages.end() && found->second.version == entry.second.version;
            });
    }
}
