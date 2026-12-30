#pragma once

#include <filesystem>
#include <map>
#include <string>

namespace tests::testFramework
{
    // Files in a temporary folder given to an mType process of its own: for
    // what only the command line shows, and for errors that would end the
    // test's process. The user's libraries are not seen: the home folder of the
    // process is HOME, below the temporary folder.
    class CommandLineProject
    {
    public:
        using Files = std::map<std::string, std::string>;
        inline static const std::string HOME = "home";
        inline static const std::string REGISTRY = HOME + "/.mtype/registry";

        CommandLineProject(const std::string& name, const Files& files);

        // Runs `mType <options> <file> <optionsAfter>` and returns what it
        // printed, stderr included. Skips the test when mType's own path is
        // not known.
        std::string mType(const std::string& options, const std::string& file,
                          const std::string& optionsAfter = "") const;

        // Runs `mType --debug <file>` for a debugger that sends `commands` and
        // then keeps the program's input open, or closes it. Gives what the
        // program printed, stderr included, and "ended with <0 or 1>".
        enum class Input { Open, Closed };
        std::string debug(const std::string& file, const std::string& commands, Input after = Input::Open) const;

        // Starts the commands in this folder of the project, not in the test's.
        void startIn(const std::string& subfolder);

        // Runs a program that was built into the folder; `file` is its path
        // without the system's extension.
        std::string runBuilt(const std::string& file) const;

        void add(const std::string& name, const std::string& text) const;
        bool has(const std::string& file) const;
        std::filesystem::path path(const std::string& file) const;

    private:
        std::string run(const std::string& command) const;
        std::string textOf(const std::string& file) const;

        std::filesystem::path folder;
        std::string start;  // goes before a command
    };

    // Throws unless `output`, which `command` printed, contains `expected`.
    void requireText(const std::string& output, const std::string& expected, const std::string& command);

    // The reverse: `output` must not contain `unexpected`.
    void requireNoText(const std::string& output, const std::string& unexpected, const std::string& command);
}
