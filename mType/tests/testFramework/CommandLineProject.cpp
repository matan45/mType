#include "CommandLineProject.hpp"

#include <chrono>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <thread>

#include "LibraryConsumerExe.hpp"
#include "TestTempDir.hpp"
#include "../../util/ExecutablePath.hpp"

namespace tests::testFramework
{
    namespace fs = std::filesystem;

    CommandLineProject::CommandLineProject(const std::string& name, const Files& files)
        : folder(TestTempDir::path() / ("cli_" + name))
    {
        fs::remove_all(folder);
        for (const auto& [file, text] : files) add(file, text);
#ifdef _WIN32
        start = "set \"MTCPATH=\" & set \"USERPROFILE=" + path(HOME).string() + "\" && ";
#else
        start = "unset MTCPATH; export HOME=\"" + path(HOME).string() + "\"; ";
#endif
    }

    std::string CommandLineProject::mType(const std::string& options, const std::string& file,
                                          const std::string& optionsAfter) const
    {
        const auto self = util::executablePath();
        if (!self) throw std::runtime_error("SKIP: the path of mType is not known");
        return run("\"" + self->string() + "\" " + options + " \"" + path(file).string() + "\" " + optionsAfter);
    }

    std::string CommandLineProject::debug(const std::string& file, const std::string& commands, Input after) const
    {
        const auto self = util::executablePath();
        if (!self) throw std::runtime_error("SKIP: the path of mType is not known");
        const std::string ended = "\"" + path("ended.txt").string() + "\"";
        const std::string command = "\"" + self->string() + "\" --debug \"" + path(file).string() + "\" > \"" +
            path("output.txt").string() + "\" 2>&1 && echo ended with 0 > " + ended + " || echo ended with 1 > " + ended;
#ifdef _WIN32
        FILE* const input = _popen(("\"" + command + "\"").c_str(), "w");
#else
        FILE* const input = popen(command.c_str(), "w");
#endif
        if (!input) throw std::runtime_error("cannot run " + command);
        std::fputs(commands.c_str(), input);
        std::fflush(input);
        // A test is stopped after 10 s.
        for (int wait = 0; after == Input::Open && wait < 80 && !has("ended.txt"); ++wait)
        {
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
        }
        const bool isInTime = after == Input::Closed || has("ended.txt");
#ifdef _WIN32
        _pclose(input);
#else
        pclose(input);
#endif
        return textOf("output.txt") + (isInTime ? textOf("ended.txt") : "still running with its input open");
    }

    std::string CommandLineProject::textOf(const std::string& file) const
    {
        std::ifstream text(path(file), std::ios::binary);
        return {std::istreambuf_iterator<char>(text), {}};
    }

    void CommandLineProject::startIn(const std::string& subfolder)
    {
#ifdef _WIN32
        start += "cd /d \"" + path(subfolder).string() + "\" && ";
#else
        start += "cd \"" + path(subfolder).string() + "\" && ";
#endif
    }

    std::string CommandLineProject::run(const std::string& command) const
    {
        return captureOutput(start + command);
    }

    std::string CommandLineProject::runBuilt(const std::string& file) const
    {
#ifdef _WIN32
        return run("\"" + path(file + ".exe").string() + "\"");
#else
        return run("\"" + path(file).string() + "\"");
#endif
    }

    void CommandLineProject::add(const std::string& name, const std::string& text) const
    {
        fs::create_directories(path(name).parent_path());
        std::ofstream(path(name), std::ios::binary) << text;
    }

    bool CommandLineProject::has(const std::string& file) const
    {
        return fs::exists(path(file));
    }

    fs::path CommandLineProject::path(const std::string& file) const
    {
        return folder / file;
    }

    void requireText(const std::string& output, const std::string& expected, const std::string& command)
    {
        if (output.find(expected) != std::string::npos) return;
        throw std::runtime_error("expected \"" + expected + "\" from " + command + ", got: " + output);
    }

    void requireNoText(const std::string& output, const std::string& unexpected, const std::string& command)
    {
        if (output.find(unexpected) == std::string::npos) return;
        throw std::runtime_error("did not expect \"" + unexpected + "\" from " + command + ", got: " + output);
    }
}
