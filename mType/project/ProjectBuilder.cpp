#include "ProjectBuilder.hpp"
#include "../analysis/LibraryCodeDifferences.hpp"
#include <cstddef>
#include <filesystem>
#include "EntryFiles.hpp"
#include "../services/ParsedFiles.hpp"

namespace project
{
    ProjectBuilder::ProjectBuilder() = default;
    ProjectBuilder::~ProjectBuilder() = default;

    void ProjectBuilder::setProgressCallback(ProgressCallback callback)
    {
        progressCallback = std::move(callback);
    }

    void ProjectBuilder::setWorkspaceContext(
        const std::unordered_map<std::string, std::string>& aliases,
        const std::vector<std::string>& additionalRoots)
    {
        workspaceAliases = aliases;
        workspaceAdditionalRoots = additionalRoots;
    }

    BuildResult ProjectBuilder::build(const ProjectConfig& config)
    {
        BuildResult result;
        auto startTime = std::chrono::steady_clock::now();

        const auto& sourceFiles = config.resolvedSourceFiles;
        size_t total = sourceFiles.size();

        if (total == 0)
        {
            result.errors.push_back("No source files to compile");
            result.success = false;
            auto endTime = std::chrono::steady_clock::now();
            result.duration = std::chrono::duration_cast<std::chrono::milliseconds>(endTime - startTime);
            return result;
        }

        ensureOutputDirectories(config, sourceFiles);
        parsedFiles = std::make_shared<services::ParsedFiles>();

        for (size_t i = 0; i < total; ++i)
        {
            reportProgress(i + 1, total, sourceFiles[i]);
            buildFile(sourceFiles[i], config, result);
        }

        // The files of a failed build stay: what imports what is not known.
        if (result.success) removeRepeated(config, result);
        parsedFiles.reset();
        analysis::LibraryCodeDifferences::joinWarnings(result.warnings);
        auto endTime = std::chrono::steady_clock::now();
        result.duration = std::chrono::duration_cast<std::chrono::milliseconds>(endTime - startTime);

        return result;
    }

    void ProjectBuilder::buildFile(const std::string& sourceFile, const ProjectConfig& config, BuildResult& result)
    {
        const std::string outputPath = getOutputPath(sourceFile, config);
        try
        {
            if (compileFile(sourceFile, outputPath, config, result.warnings))
            {
                ++result.filesCompiled;
                return;
            }
        }
        catch (const std::exception& e)
        {
            result.errors.push_back(sourceFile + ": " + e.what());
        }
        ++result.filesFailed;
        result.success = false;
    }

    void ProjectBuilder::removeRepeated(const ProjectConfig& config, BuildResult& result)
    {
        result.filesWritten = result.filesCompiled;
        for (const auto& source : EntryFiles::others(config, workspaceAliases, workspaceAdditionalRoots, *parsedFiles))
        {
            std::filesystem::remove(getOutputPath(source, config));
            --result.filesWritten;
        }
    }

    void ProjectBuilder::clean(const ProjectConfig& config)
    {
        std::filesystem::path outputDir = std::filesystem::path(config.projectRoot) / config.output.directory;

        if (std::filesystem::exists(outputDir))
        {
            std::filesystem::remove_all(outputDir);
        }
    }

    void ProjectBuilder::reportProgress(size_t current, size_t total, const std::string& file)
    {
        if (progressCallback)
        {
            BuildProgress progress;
            progress.current = current;
            progress.total = total;
            progress.currentFile = file;
            progressCallback(progress);
        }
    }
}
