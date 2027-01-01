#include "InProcessLibraryConsumer.hpp"
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <system_error>
#include <utility>
#include "../../project/ProjectBuilder.hpp"
#include "../../project/ProjectConfig.hpp"
#include "../../project/ProjectConfigParser.hpp"
#include "../../services/ProgramEnd.hpp"
#include "../../services/ScriptInterpreter.hpp"

namespace tests::testFramework
{
    namespace fs = std::filesystem;

    RemoveOnExit::~RemoveOnExit()
    {
        for (const auto& path : paths)
        {
            std::error_code error;
            fs::remove_all(path, error);
            // The next test may find what is left.
            if (error) std::cerr << "cannot remove " << path.string() << ": " << error.message() << "\n";
        }
    }

    fs::path installLibrary(const std::string& libraryProject, const fs::path& consumerRoot, RemoveOnExit& cleanup)
    {
        project::ProjectConfigParser parser;
        auto libConfig = parser.parse(libraryProject);
        if (!libConfig) throw std::runtime_error("cannot parse " + libraryProject);
        const fs::path libOut = fs::path(libConfig->projectRoot) / libConfig->output.directory;
        cleanup.paths.push_back(libOut);
        fs::create_directories(libOut);
        const std::string fileName = libConfig->name + ".mtcLib";
        const std::string libPath = (libOut / fileName).string();
        auto libResult = project::ProjectBuilder().buildLibrary(*libConfig, libPath);
        if (!libResult.success)
            throw std::runtime_error(libConfig->name + " build failed: " +
                                     (libResult.errors.empty() ? "unknown" : libResult.errors[0]));

        cleanup.paths.push_back(consumerRoot / "libs");
        fs::create_directories(consumerRoot / "libs");
        const fs::path installed = consumerRoot / "libs" / fileName;
        fs::copy_file(libPath, installed, fs::copy_options::overwrite_existing);
        return installed;
    }

    std::string runConsumerInProcess(services::ScriptInterpreter& interp, const std::string& consumerProject,
                                     const fs::path& library, const std::string& className,
                                     const std::string& method, const std::vector<value::Value>& args,
                                     bool completeFirst)
    {
        project::ProjectConfigParser parser;
        auto config = parser.parse(consumerProject);
        if (!config) throw std::runtime_error("cannot parse " + consumerProject);
        auto program = project::ProjectBuilder().compileToProgram(*config);

        std::ostringstream captured;
        std::streambuf* previous = std::cout.rdbuf(captured.rdbuf());
        try
        {
            interp.loadFromProgram(std::move(program), completeFirst);
            interp.addLibrarySearchPath(fs::path(consumerProject).parent_path().string());
            // The libraries this one depends on are installed beside it.
            interp.addLibrarySearchPath(library.parent_path().string());
            interp.loadLibrariesWithDependencies({library.string()});
            interp.runStaticInitializersForLoadedPrograms();
            interp.callStaticMethod(className, method, args);
            services::runToEnd(*interp.getVM());
        }
        catch (...)
        {
            std::cout.rdbuf(previous);
            throw;
        }
        std::cout.rdbuf(previous);
        return captured.str();
    }
}
