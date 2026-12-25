#include "ProjectPackages.hpp"
#include "PathText.hpp"

#include <filesystem>
#include <fstream>
#include <iterator>
#include <optional>
#include <regex>
#include <system_error>
#include <vector>

namespace fs = std::filesystem;

namespace mtype::lsp {

namespace {

std::optional<fs::path> projectFileIn(const fs::path& folder) {
    std::error_code error;
    for (fs::directory_iterator it(folder, error), end; !error && it != end; it.increment(error)) {
        const std::string name = PathText::toUtf8(it->path().filename());
        const std::string suffix = ".mtproj";
        if (name.size() >= suffix.size() && name.compare(name.size() - suffix.size(), suffix.size(), suffix) == 0) {
            return it->path();
        }
    }
    return std::nullopt;
}

// The names of the <tag>s. A value may hold a '>' (a range of versions), but
// no '<', and stand in either quotes.
std::vector<std::string> namesOf(const std::string& tag, const std::string& text) {
    const std::regex pattern("<" + tag + R"x(\b[^<]*?\bName\s*=\s*(["'])([^<]*?)\1)x");
    std::vector<std::string> names;
    for (std::sregex_iterator it(text.begin(), text.end(), pattern), end; it != end; ++it) {
        names.push_back((*it)[2].str());
    }
    return names;
}

} // namespace

ProjectPackages ProjectPackages::above(const std::string& filePath) {
    ProjectPackages result;
    for (fs::path folder = PathText::toPath(filePath).parent_path(); !folder.empty(); folder = folder.parent_path()) {
        const auto file = projectFileIn(folder);
        if (!file) {
            if (folder == folder.parent_path()) break;
            continue;
        }
        result.projectFound = true;
        std::ifstream stream(*file, std::ios::binary);
        const std::string text{std::istreambuf_iterator<char>(stream), {}};
        if (const auto names = namesOf("Project", text); !names.empty()) result.projectName = names.front();
        for (const auto& name : namesOf("Package", text)) result.names.insert(name);
        // An entity would have to be decoded before names are compared.
        result.certain = !text.empty() && text.find('&') == std::string::npos;
        return result;
    }
    return result;
}

} // namespace mtype::lsp
