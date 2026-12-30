#include "WorkspaceTestSuite.hpp"

#include <filesystem>
#include <stdexcept>
#include <string>
#include <vector>

#include "../testFramework/CommandLineProject.hpp"
#include "../testFramework/LibraryConsumerExe.hpp"

// MYT-757: --clean deletes what a build wrote below the project folder, and
// nothing else. A project file can name any folder to build into.
namespace tests::testSuite
{
    using namespace testFramework;
    namespace fs = std::filesystem;

    namespace
    {
        std::string projectInto(const std::string& output, const std::string& name = "app")
        {
            return "<Project Name=\"" + name + "\" Version=\"1.0.0\">\n  <Source><Include>src/*.mt</Include></Source>\n"
                   "  <Output Directory=\"" + output + "\" />\n</Project>\n";
        }

        CommandLineProject projectWithNeighbour(const std::string& name)
        {
            return CommandLineProject(name, {{"app/app.mtproj", projectInto("build")}, {"app/src/Main.mt", "print(1);\n"},
                                             {"app/docs/notes.txt", "mine"}, {"keep/notes.txt", "mine"}});
        }

        // A link to a folder; on Windows a junction, which needs no privilege.
        void link(const CommandLineProject& project, const std::string& at, const std::string& to)
        {
            fs::create_directories(project.path(at).parent_path());
#ifdef _WIN32
            captureOutput("mklink /J \"" + project.path(at).make_preferred().string() + "\" \"" +
                          project.path(to).make_preferred().string() + "\"");
#else
            fs::create_directory_symlink(project.path(to), project.path(at));
#endif
            if (!project.has(at + "/notes.txt")) throw std::runtime_error("SKIP: no link to a folder could be made");
        }

        void requireKept(const CommandLineProject& project, const std::string& file)
        {
            if (!project.has(file)) throw std::runtime_error("--clean deleted " + file);
        }

        void checkBuildFolder()
        {
            const auto project = projectWithNeighbour("clean_build");
            for (const std::string output : {"build", "out/of/it", "./build/../build"})
            {
                project.add("app/app.mtproj", projectInto(output));
                requireText(project.mType("--build", "app/app.mtproj"), "Build succeeded", "mType --build");
                requireText(project.mType("--clean", "app/app.mtproj"), "Clean completed", "mType --clean, " + output);
                if (project.has("app/" + output)) throw std::runtime_error("--clean left " + output);
            }
            requireText(project.mType("--clean", "app/app.mtproj"), "Clean completed", "mType --clean, no folder");
            requireKept(project, "app/src/Main.mt");
        }

        // A build may write there: only the deletion is refused.
        void checkFolderOutside()
        {
            const auto project = projectWithNeighbour("clean_outside");
            const std::vector<std::string> outside{"../keep", "../app-build/../keep", project.path("keep").generic_string()};
            for (const auto& output : outside)
            {
                project.add("app/app.mtproj", projectInto(output));
                requireText(project.mType("--build", "app/app.mtproj"), "Build succeeded", "mType --build, " + output);
                const std::string cleaned = project.mType("--clean", "app/app.mtproj");
                requireText(cleaned, "is not below the project folder", "mType --clean, " + output);
                requireText(cleaned, "keep", "mType --clean, " + output);
                requireKept(project, "keep/notes.txt");
                requireKept(project, "keep/src/Main.mtc");
            }
        }

        void checkFile()
        {
            const auto project = projectWithNeighbour("clean_file");
            project.add("app/app.mtproj", projectInto("notes"));
            project.add("app/notes", "mine");
            requireText(project.mType("--clean", "app/app.mtproj"), "notes is a file", "mType --clean");
            requireKept(project, "app/notes");
        }

        // The compiled packages of the project; mtpm does not bring them back.
        void checkLibraries()
        {
            const auto project = projectWithNeighbour("clean_libraries");
            project.add("app/libs/Tool.mtcLib", "mine");
            project.add("app/app.mtproj", projectInto("libs"));
            requireText(project.mType("--clean", "app/app.mtproj"), "has the libraries of the project", "mType --clean");
            requireKept(project, "app/libs/Tool.mtcLib");

            project.add("app/app.mtproj", projectInto("out"));
            project.add("app/out/libs/Tool.mtcLib", "copied beside the executable");
            requireText(project.mType("--clean", "app/app.mtproj"), "Clean completed", "mType --clean, libs of a build");
            if (project.has("app/out")) throw std::runtime_error("--clean left the output folder");
        }

        void checkSourceFolder()
        {
            const auto project = projectWithNeighbour("clean_sources");
            project.add("app/app.mtproj", projectInto("other"));
            project.add("app/other/deep/Mine.mt", "print(2);\n");
            const std::string cleaned = project.mType("--clean", "app/app.mtproj");
            requireText(cleaned, "has a file that no build writes", "mType --clean");
            requireText(cleaned, "Mine.mt", "mType --clean");
            requireKept(project, "app/other/deep/Mine.mt");
        }

        void checkLinks()
        {
            const auto project = projectWithNeighbour("clean_links");
            link(project, "app/build", "keep");
            requireText(project.mType("--clean", "app/app.mtproj"), "is not below the project folder", "mType --clean, a link");
            requireKept(project, "keep/notes.txt");

            // In the output folder a link goes, not what it leads to.
            project.add("app/app.mtproj", projectInto("out"));
            link(project, "app/out/linked", "keep");
            requireText(project.mType("--clean", "app/app.mtproj"), "Clean completed", "mType --clean, a link in it");
            if (project.has("app/out")) throw std::runtime_error("--clean left the output folder");
            requireKept(project, "keep/notes.txt");
        }

        void checkWorkspace()
        {
            const auto project = projectWithNeighbour("clean_workspace");
            project.add("all.mtworkspace", "<Workspace Name=\"all\" Version=\"1.0.0\">\n  <Members>\n    <Member Path=\"app\" />\n"
                                           "    <Member Path=\"other\" />\n  </Members>\n</Workspace>\n");
            project.add("other/other.mtproj", projectInto("../keep", "other"));
            project.add("other/src/Main.mt", "print(3);\n");
            requireText(project.mType("--build", "app/app.mtproj"), "Build succeeded", "mType --build");
            requireText(project.mType("--clean", "all.mtworkspace"), "is not below the project folder", "mType --clean");
            requireKept(project, "keep/notes.txt");
            requireKept(project, "app/build/src/Main.mtc");
        }
    }

    void WorkspaceTestSuite::setupCleanTests()
    {
        const auto add = [this](const std::string& name, void (*check)()) {
            addCallbackTest("MYT-757 --clean " + name, "", [check](services::ScriptAPI&) { check(); });
        };
        add("deletes the output folder of the project", checkBuildFolder);
        add("refuses a folder outside the project", checkFolderOutside);
        add("refuses a folder with source files", checkSourceFolder);
        add("refuses a file", checkFile);
        add("refuses the folder of the project's libraries", checkLibraries);
        add("does not go through links", checkLinks);
        add("of a workspace deletes nothing when it refuses a member", checkWorkspace);
    }
}
