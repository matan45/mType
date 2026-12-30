#pragma once

#include <filesystem>
#include <functional>
#include <memory>
#include <string>
#include <vector>
#include "InProcessLibraryConsumer.hpp"
#include "../../vm/bytecode/BytecodeProgram.hpp"

namespace project
{
    struct ProjectConfig;
}

namespace tests::testFramework
{
    // Source projects in a folder of their own, removed afterwards: a test's
    // libraries and the program that uses them, from source text.
    class TempProjects
    {
    public:
        explicit TempProjects(const std::string& name);

        // Builds <name>.mtcLib from `source`; `folder` keeps versions apart.
        // It depends on the library `package` of libs/ when that names one.
        std::filesystem::path library(const std::string& name, const std::string& source,
                                      const std::string& folder = "libs", const std::string& package = "");

        // Compiles a main program, against the library `package` of libs/
        // when it names one.
        vm::bytecode::BytecodeProgram program(const std::string& source, const std::string& package = "");

    private:
        std::unique_ptr<project::ProjectConfig> project(const std::string& folder, const std::string& name,
                                                        const std::string& source, const std::string& package);

        std::filesystem::path root;
        RemoveOnExit cleanup;
    };

    // Throws unless `compile` throws a message that has `expected` in it; `call` names what it compiles.
    void requireRefused(const std::string& call, const std::string& expected, const std::function<void()>& compile);

    // Loads the program and the libraries, then runs the static initializers.
    void loadWithLibraries(services::ScriptInterpreter& interp, vm::bytecode::BytecodeProgram program,
                           const std::vector<std::filesystem::path>& libraries);
}
