#include "LibraryConsumerExe.hpp"
#include <cstdio>
#include <filesystem>
#include <stdexcept>
#include "LauncherSearchPaths.hpp"
#include "../../project/ProjectBuilder.hpp"
#include "../../project/ProjectConfig.hpp"
#include "../../project/ProjectConfigParser.hpp"
#ifndef _WIN32
#include <sys/wait.h>
#endif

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

        int closeProgram(FILE* pipe)
        {
#ifdef _WIN32
            return _pclose(pipe);
#else
            const int status = pclose(pipe);
            return WIFEXITED(status) ? WEXITSTATUS(status) : 128 + WTERMSIG(status);
#endif
        }
    }

    ProgramRun runProgram(const std::string& command)
    {
#ifdef _WIN32
        // cmd.exe removes one pair of quotes around the whole line.
        FILE* pipe = _popen(("\"" + command + " 2>&1\"").c_str(), "r");
#else
        FILE* pipe = popen((command + " 2>&1").c_str(), "r");
#endif
        if (!pipe) throw std::runtime_error("cannot run " + command);
        ProgramRun run{};
        char buffer[256];
        while (fgets(buffer, sizeof(buffer), pipe)) run.output += buffer;
        run.exitCode = closeProgram(pipe);
        return run;
    }

    std::string captureOutput(const std::string& command) { return runProgram(command).output; }

    ProgramRun runProjectExe(const std::string& project, RemoveOnExit& cleanup)
    {
        project::ProjectConfigParser parser;
        auto config = parser.parse(project);
        if (!config) throw std::runtime_error("cannot parse " + project);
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
        return runProgram("\"" + exePath + "\"");
    }

    std::string runConsumerExe(const std::string& consumerProject, RemoveOnExit& cleanup)
    {
        return runProjectExe(consumerProject, cleanup).output;
    }
}
