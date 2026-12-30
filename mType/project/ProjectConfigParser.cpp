#include "ProjectConfigParser.hpp"
#include "ProjectDiscovery.hpp"
#include "ProjectNames.hpp"
#include "../errors/FileException.hpp"
#include "../services/FileReader.hpp"
#include <stdexcept>
#include <algorithm>
#include <set>

namespace project
{
    namespace
    {
        // Refuses the value of an attribute, at its place in the project file.
        void requireNoProblem(const std::string& problem, const std::string& what, const XmlElement& element,
                              const std::string& attribute, const std::string& file)
        {
            if (problem.empty()) return;
            const auto place = element.valuePositions.at(attribute);
            throw errors::FileException(
                what + " '" + element.attributes.at(attribute) + "' " + problem,
                errors::SourceLocation(file, static_cast<int>(place.line), static_cast<int>(place.column)));
        }

        void requirePackageNames(const XmlElement& dependencies, const std::string& file)
        {
            for (const auto& package : dependencies.children)
            {
                if (package.tagName != "Package") continue;
                for (const char* attribute : {"Name", "Version"})
                {
                    if (package.attributes.count(attribute)) continue;
                    throw errors::FileException(
                        std::string("<Package> has no ") + attribute,
                        errors::SourceLocation(file, static_cast<int>(package.position.line),
                                               static_cast<int>(package.position.column)));
                }
                requireNoProblem(ProjectNames::problemWithName(package.attributes.at("Name")), "Package name",
                                 package, "Name", file);
                requireNoProblem(ProjectNames::problemWithVersionRange(package.attributes.at("Version")),
                                 "Package version", package, "Version", file);
            }
        }

        // MYT-757: names of files and folders come from these.
        void requireNames(const XmlElement& project, const std::string& file)
        {
            if (const auto name = project.attributes.find("Name"); name != project.attributes.end() && !name->second.empty())
            {
                requireNoProblem(ProjectNames::problemWithName(name->second), "Project name", project, "Name", file);
            }
            if (const auto version = project.attributes.find("Version"); version != project.attributes.end())
            {
                requireNoProblem(ProjectNames::problemWithVersion(version->second), "Project version", project,
                                 "Version", file);
            }
            for (const auto& child : project.children)
            {
                if (child.tagName == "Dependencies") requirePackageNames(child, file);
            }
        }
    }

    ProjectConfigParser::ProjectConfigParser() = default;
    ProjectConfigParser::~ProjectConfigParser() = default;

    std::unique_ptr<ProjectConfig> ProjectConfigParser::parse(const std::string& mtprojPath)
    {
        lexer::FileReader reader;
        auto config = parseText(reader.readFile(mtprojPath), mtprojPath);

        std::filesystem::path projPath(mtprojPath);
        std::filesystem::path projectRoot = projPath.parent_path();
        if (projectRoot.empty())
        {
            projectRoot = std::filesystem::current_path();
        }
        config->projectRoot = std::filesystem::canonical(projectRoot).string();

        resolveSourceFiles(*config);
        validateConfig(*config);

        return config;
    }

    std::unique_ptr<ProjectConfig> ProjectConfigParser::parseText(const std::string& content,
                                                                  const std::string& mtprojPath)
    {
        const auto root = xmlParser.parse(content);

        if (root.tagName != "Project")
        {
            throw std::runtime_error("Invalid .mtproj file: root element must be <Project>");
        }

        requireNames(root, mtprojPath);
        auto config = std::make_unique<ProjectConfig>();
        populateConfig(root, *config);
        return config;
    }

    std::optional<std::string> ProjectConfigParser::findProject(const std::string& startDir)
    {
        std::filesystem::path current = std::filesystem::absolute(startDir);

        while (true)
        {
            if (auto projectFile = fileWithExtension(current, ".mtproj"))
            {
                return projectFile;
            }

            auto parent = current.parent_path();
            if (parent == current)
            {
                break;
            }
            current = parent;
        }

        return std::nullopt;
    }

    void ProjectConfigParser::populateConfig(const XmlElement& root, ProjectConfig& config)
    {
        auto nameIt = root.attributes.find("Name");
        if (nameIt != root.attributes.end())
        {
            config.name = nameIt->second;
        }

        auto versionIt = root.attributes.find("Version");
        if (versionIt != root.attributes.end())
        {
            config.version = versionIt->second;
        }

        for (const auto& child : root.children)
        {
            if (child.tagName == "Source")
            {
                parseSourceElement(child, config.source);
            }
            else if (child.tagName == "Output")
            {
                parseOutputElement(child, config.output);
            }
            else if (child.tagName == "Imports")
            {
                parseImportsElement(child, config.imports);
            }
            else if (child.tagName == "Dependencies")
            {
                parseDependenciesElement(child, config.dependencies);
            }
        }
    }

    void ProjectConfigParser::parseSourceElement(const XmlElement& element, SourceConfig& source)
    {
        for (const auto& child : element.children)
        {
            if (child.tagName == "Include")
            {
                if (!child.content.empty())
                {
                    source.include.push_back(child.content);
                }
            }
            else if (child.tagName == "Exclude")
            {
                if (!child.content.empty())
                {
                    source.exclude.push_back(child.content);
                }
            }
        }
    }

    void ProjectConfigParser::parseOutputElement(const XmlElement& element, OutputConfig& output)
    {
        auto dirIt = element.attributes.find("Directory");
        if (dirIt != element.attributes.end())
        {
            output.directory = dirIt->second;
        }
    }

    void ProjectConfigParser::parseImportsElement(const XmlElement& element, ImportsConfig& imports)
    {
        for (const auto& child : element.children)
        {
            if (child.tagName == "SearchPath")
            {
                if (!child.content.empty())
                {
                    imports.searchPaths.push_back(child.content);
                }
            }
            else if (child.tagName == "Alias")
            {
                auto nameIt = child.attributes.find("Name");
                auto pathIt = child.attributes.find("Path");

                if (nameIt != child.attributes.end() && pathIt != child.attributes.end())
                {
                    imports.aliases[nameIt->second] = pathIt->second;
                }
            }
        }
    }

    void ProjectConfigParser::parseDependenciesElement(const XmlElement& element, DependenciesConfig& deps)
    {
        for (const auto& child : element.children)
        {
            if (child.tagName == "Package")
            {
                PackageDependency dep;
                dep.name = child.attributes.at("Name");  // requirePackageNames
                dep.versionRange = child.attributes.at("Version");

                auto sourceIt = child.attributes.find("Source");
                if (sourceIt != child.attributes.end())
                {
                    dep.source = sourceIt->second;
                }

                deps.packages.push_back(dep);
            }
        }
    }

    void ProjectConfigParser::resolveSourceFiles(ProjectConfig& config)
    {
        std::set<std::string> includedFiles;
        std::set<std::string> excludedFiles;

        std::filesystem::path baseDir(config.projectRoot);
        if (config.projectRoot.empty() || !std::filesystem::exists(baseDir))
        {
            throw std::runtime_error("Project root does not exist: " + config.projectRoot);
        }

        for (const auto& pattern : config.source.include)
        {
            auto files = globMatcher.matchFiles(pattern, baseDir);
            for (const auto& file : files)
            {
                includedFiles.insert(file);
            }
        }

        for (const auto& pattern : config.source.exclude)
        {
            auto files = globMatcher.matchFiles(pattern, baseDir);
            for (const auto& file : files)
            {
                excludedFiles.insert(file);
            }
        }

        // Auto-exclude project artifacts the user almost never wants in the
        // bundle: `mt_modules/` (installed dep source — resolved through
        // @aliases at import time) and the configured output directory
        // (compiled artifacts from prior builds). This is the convention every
        // package manager follows (node_modules, vendor/, target/, etc.) — a
        // user's `<Include>**/*.mt</Include>` always means "my source", not
        // "my source plus everything mtpm has put on disk".
        auto isAutoExcluded = [&](const std::filesystem::path& file) {
            std::error_code ec;
            std::filesystem::path canonical = std::filesystem::weakly_canonical(file, ec);
            if (ec) canonical = file;

            std::filesystem::path mtModules =
                std::filesystem::weakly_canonical(
                    std::filesystem::path(config.projectRoot) / "mt_modules", ec);
            std::filesystem::path outputDir =
                std::filesystem::weakly_canonical(
                    std::filesystem::path(config.projectRoot) / config.output.directory, ec);

            auto startsWith = [](const std::filesystem::path& path,
                                 const std::filesystem::path& prefix) {
                auto pathIt = path.begin();
                auto prefixIt = prefix.begin();
                for (; prefixIt != prefix.end(); ++prefixIt, ++pathIt) {
                    if (pathIt == path.end() || *pathIt != *prefixIt) return false;
                }
                return true;
            };

            return startsWith(canonical, mtModules) || startsWith(canonical, outputDir);
        };

        for (const auto& file : includedFiles)
        {
            if (excludedFiles.find(file) != excludedFiles.end()) continue;
            if (isAutoExcluded(file)) continue;
            config.resolvedSourceFiles.push_back(file);
        }

        std::sort(config.resolvedSourceFiles.begin(), config.resolvedSourceFiles.end());
    }

    void ProjectConfigParser::validateConfig(const ProjectConfig& config)
    {
        if (config.name.empty())
        {
            throw std::runtime_error("Project name is required (use Name attribute on <Project>)");
        }

        if (config.source.include.empty())
        {
            throw std::runtime_error("At least one <Include> pattern is required in <Source>");
        }

        if (config.resolvedSourceFiles.empty())
        {
            throw std::runtime_error("No source files matched the include patterns");
        }
    }
}
