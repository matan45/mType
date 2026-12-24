#include "ProjectBuilder.hpp"
#include "ParsedProject.hpp"
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <string>
#include <utility>
#include "mtclib/MtcLibBuilder.hpp"
#include "mtclib/MtcLibSerializer.hpp"
#include "mtclib/ContentHash.hpp"
#include "../environment/EnvironmentBuilder.hpp"
#include "../version/Version.hpp"

namespace project
{
    namespace
    {
        // Everything that goes into the library. An imported file does, also
        // from outside the project (a search path, a standard library), so do
        // the project's name and version, the packages it is linked with and the
        // compiler.
        uint64_t sourceHashOf(const ProjectConfig& config, const ParsedProject& parsed)
        {
            auto files = parsed.imports->getImportedFiles();
            std::sort(files.begin(), files.end());  // kept in a hash set
            std::string text = std::to_string(mtclib::ContentHash::hashFiles(files)) + '\n' + config.name + '\n' +
                               config.version + '\n' + mType::version::getVersionString();
            for (const auto& package : config.dependencies.packages)
            {
                text += '\n' + package.name + ' ' + package.versionRange;
            }
            for (const auto& package : parsed.packages)
            {
                text += '\n' + package.name + ' ' + package.version + ' ' + std::to_string(package.sourceHash);
            }
            return mtclib::ContentHash::hashBytes(text.data(), text.size());
        }

        bool wasBuiltFrom(uint64_t sourceHash, const std::string& libraryPath)
        {
            std::ifstream file(libraryPath, std::ios::binary);
            if (!file) return false;
            try
            {
                return mtclib::MtcLibSerializer::deserialize(file).metadata.sourceHash == sourceHash;
            }
            catch (...)
            {
                return false;  // corrupt, or of another format version
            }
        }
    }

    BuildResult ProjectBuilder::buildLibrary(const ProjectConfig& config, const std::string& outputPath)
    {
        environment::EnvironmentBuilder envBuilder;
        auto environment = envBuilder.build();
        return buildLibrary(config, outputPath, environment);
    }

    BuildResult ProjectBuilder::buildLibrary(const ProjectConfig& config, const std::string& outputPath,
                                              std::shared_ptr<environment::Environment> environment)
    {
        BuildResult result;
        auto startTime = std::chrono::steady_clock::now();

        const auto& sourceFiles = config.resolvedSourceFiles;

        if (sourceFiles.empty())
        {
            result.errors.push_back("No source files to compile");
            result.success = false;
            auto endTime = std::chrono::steady_clock::now();
            result.duration = std::chrono::duration_cast<std::chrono::milliseconds>(endTime - startTime);
            return result;
        }

        try
        {
            ParsedProject parsed = parse(config, environment);

            // Incremental build: skip recompilation if nothing in it has changed.
            const uint64_t currentSourceHash = sourceHashOf(config, parsed);
            if (wasBuiltFrom(currentSourceHash, outputPath))
            {
                auto endTime = std::chrono::steady_clock::now();
                result.duration = std::chrono::duration_cast<std::chrono::milliseconds>(endTime - startTime);
                return result;
            }

            reportProgress(1, 1, "Building library...");

            auto program = compile(parsed);
            result.warnings = std::move(parsed.warnings);

            std::filesystem::path outPath(outputPath);
            if (outPath.has_parent_path() && !std::filesystem::exists(outPath.parent_path()))
            {
                std::filesystem::create_directories(outPath.parent_path());
            }

            auto exportRegistry = environment->getExportRegistry();
            auto mtcLib = mtclib::MtcLibBuilder::build(
                std::move(program), config, exportRegistry ? *exportRegistry : environment::registry::ExportRegistry{});
            mtcLib.metadata.sourceHash = currentSourceHash;

            std::ofstream outFile(outputPath, std::ios::binary);
            if (!outFile)
            {
                throw std::runtime_error("Could not create output file: " + outputPath);
            }
            mtclib::MtcLibSerializer::serialize(mtcLib, outFile);
            outFile.close();

            result.filesCompiled = sourceFiles.size();
        }
        catch (const std::exception& e)
        {
            result.success = false;
            result.errors.push_back(e.what());
        }

        auto endTime = std::chrono::steady_clock::now();
        result.duration = std::chrono::duration_cast<std::chrono::milliseconds>(endTime - startTime);

        return result;
    }
}
