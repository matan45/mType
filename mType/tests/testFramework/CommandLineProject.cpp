#include "CommandLineProject.hpp"

#include <fstream>
#include <stdexcept>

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
    }

    std::string CommandLineProject::mType(const std::string& options, const std::string& file,
                                          const std::string& optionsAfter) const
    {
        const auto self = util::executablePath();
        if (!self) throw std::runtime_error("SKIP: the path of mType is not known");
        return run("\"" + self->string() + "\" " + options + " \"" + path(file).string() + "\" " + optionsAfter);
    }

    void CommandLineProject::startIn(const std::string& subfolder)
    {
#ifdef _WIN32
        start = "cd /d \"" + path(subfolder).string() + "\" && ";
#else
        start = "cd \"" + path(subfolder).string() + "\" && ";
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
