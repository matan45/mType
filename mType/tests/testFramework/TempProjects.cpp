#include "TempProjects.hpp"
#include <exception>
#include <fstream>
#include <stdexcept>
#include <utility>
#include "../../project/ProjectBuilder.hpp"
#include "../../project/ProjectConfig.hpp"
#include "../../project/ProjectConfigParser.hpp"
#include "../../services/ScriptInterpreter.hpp"

namespace tests::testFramework
{
    namespace fs = std::filesystem;

    TempProjects::TempProjects(const std::string& name)
        : root(fs::temp_directory_path() / ("mtype_shared_programs_" + name))
    {
        fs::remove_all(root);
        fs::create_directories(root);
        cleanup.paths.push_back(root);
    }

    fs::path TempProjects::library(const std::string& name, const std::string& source, const std::string& folder,
                                   const std::string& package)
    {
        const auto config = project(name + "_" + folder, name, source, package);
        fs::create_directories(root / folder);
        const fs::path output = root / folder / (name + ".mtcLib");
        const auto result = project::ProjectBuilder().buildLibrary(*config, output.string());
        if (!result.success)
        {
            throw std::runtime_error(name + " should build: " + (result.errors.empty() ? "" : result.errors[0]));
        }
        return output;
    }

    vm::bytecode::BytecodeProgram TempProjects::program(const std::string& source, const std::string& package)
    {
        const auto config = project("main", "Main", source, package);
        return project::ProjectBuilder().compileToProgram(*config);
    }

    std::unique_ptr<project::ProjectConfig> TempProjects::project(const std::string& folder, const std::string& name,
                                                                  const std::string& source,
                                                                  const std::string& package)
    {
        const fs::path dir = root / folder;
        fs::remove_all(dir);
        fs::create_directories(dir / "src");
        std::ofstream(dir / "src" / "Source.mt") << source;
        std::string xml = "<Project Name=\"" + name + "\" Version=\"1.0.0\">\n"
                          "<Source><Include>src/**/*.mt</Include></Source><Output Directory=\"build\" />\n"
                          "<Imports><SearchPath>" + fs::absolute("mType/tests/testFiles/lib").generic_string() +
                          "</SearchPath></Imports>\n";
        if (!package.empty())
        {
            // All of them: the package may depend on another one.
            fs::copy(root / "libs", dir / "libs");
            xml += "<Dependencies><Package Name=\"" + package + "\" Version=\"1.0.0\" /></Dependencies>\n";
        }
        const fs::path file = dir / (name + ".mtproj");
        std::ofstream(file) << xml << "</Project>\n";
        auto config = project::ProjectConfigParser().parse(file.string());
        if (!config) throw std::runtime_error("cannot parse " + file.string());
        return config;
    }

    void requireRefused(const std::string& call, const std::string& expected, const std::function<void()>& compile)
    {
        std::string got = "no error";
        try
        {
            compile();
        }
        catch (const std::exception& e)
        {
            got = e.what();
        }
        if (got.find(expected) == std::string::npos)
        {
            throw std::runtime_error(call + ": expected '" + expected + "', got '" + got + "'");
        }
    }

    void loadWithLibraries(services::ScriptInterpreter& interp, vm::bytecode::BytecodeProgram program,
                           const std::vector<fs::path>& libraries)
    {
        interp.loadFromProgram(std::move(program), false);
        for (const auto& library : libraries) interp.loadLibraryWithDependencies(library.string());
        interp.runStaticInitializersForLoadedPrograms();
    }
}
