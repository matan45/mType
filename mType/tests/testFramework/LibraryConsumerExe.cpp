#include "LibraryConsumerExe.hpp"
#include <cstdio>
#include <filesystem>
#include <stdexcept>
#include "LauncherSearchPaths.hpp"
#include "../../project/ProjectBuilder.hpp"
#include "../../project/ProjectConfig.hpp"
#include "../../project/ProjectConfigParser.hpp"

namespace tests::testFramework
{
    namespace fs = std::filesystem;

    namespace
    {
        std::string findLauncher()
        {
#ifdef _WIN32
            const std::string launcherName = "mtype-launcher.exe";
#else
            const std::string launcherName = "mtype-launcher";
#endif
            for (const auto& candidate : ::tests::launcherSearchPaths("mtype-launcher", launcherName))
                if (fs::exists(candidate)) return candidate;
            throw std::runtime_error("SKIP: mtype-launcher not found (build it first)");
        }

        std::string runAndCapture(const std::string& exePath)
        {
            const std::string command = "\"" + exePath + "\" 2>&1";
#ifdef _WIN32
            FILE* pipe = _popen(command.c_str(), "r");
#else
            FILE* pipe = popen(command.c_str(), "r");
#endif
            if (!pipe) throw std::runtime_error("cannot run " + exePath);
            std::string output;
            char buffer[256];
            while (fgets(buffer, sizeof(buffer), pipe)) output += buffer;
#ifdef _WIN32
            _pclose(pipe);
#else
            pclose(pipe);
#endif
            return output;
        }
    }

    std::string runConsumerExe(const std::string& consumerProject, RemoveOnExit& cleanup)
    {
        project::ProjectConfigParser parser;
        auto config = parser.parse(consumerProject);
        if (!config) throw std::runtime_error("cannot parse " + consumerProject);
        const fs::path out = fs::path(config->projectRoot) / config->output.directory;
        cleanup.paths.push_back(out);
#ifdef _WIN32
        const std::string exePath = (out / (config->name + ".exe")).string();
#else
        const std::string exePath = (out / config->name).string();
#endif
        auto result = project::ProjectBuilder().buildExecutable(*config, exePath, findLauncher());
        if (!result.success)
            throw std::runtime_error(config->name + " build failed: " +
                                     (result.errors.empty() ? "unknown" : result.errors[0]));
        return runAndCapture(exePath);
    }
}
