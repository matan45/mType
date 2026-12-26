#include "ProjectConfigProviderTestSuite.hpp"
#include "../src/utils/PathText.hpp"
#include "../src/utils/ProjectConfigProvider.hpp"
#include "../src/utils/UriUtils.hpp"
#include "LspSession.hpp"
#include "TempDir.hpp"

#include <filesystem>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace mtype::lsp::test {

namespace {

std::string project(const std::string& imports) {
    return "<Project Name=\"p\" Version=\"1.0.0\">\n  <Imports>" + imports + "</Imports>\n</Project>\n";
}

const std::string kLibs = "<SearchPath>libs</SearchPath>";

// A class that a file sees only through the import rules of its project.
std::string fileUsing(const std::string& type) {
    return "import { " + type + " } from \"" + type + ".mt\";\n" + type + " value = new " + type + "();\n";
}

// A server with `root`, a folder of the directory, as its workspace.
struct Projects {
    TempDir dir;
    LspSession session;

    void write(const std::string& relativePath, const std::string& text) { dir.createFile(relativePath, text); }

    // A project in `folder` whose libs/ has a class `type`.
    void writeProject(const std::string& folder, const std::string& type) {
        write(folder + "/app.mtproj", project(kLibs));
        write(folder + "/libs/" + type + ".mt", "class " + type + " {}\n");
    }

    std::string uri(const std::string& relativePath) const {
        return UriUtils::filePathToUri(dir.path() + "/" + relativePath);
    }

    void start(const std::string& root = "") {
        session.initialize({{"rootUri", uri(root)}, {"capabilities", json::object()}});
    }

    // Opens the file; the messages of its diagnostics.
    std::string problems(const std::string& relativePath, const std::string& text) {
        write(relativePath, text);
        session.open(uri(relativePath), text);
        session.pump();
        return lastProblems(relativePath);
    }

    std::string lastProblems(const std::string& relativePath) const {
        std::string messages = "never published";
        for (const json& published : session.notifications("textDocument/publishDiagnostics")) {
            if (published.at("uri") != uri(relativePath)) continue;
            messages.clear();
            for (const json& diagnostic : published.at("diagnostics")) {
                messages += diagnostic.at("message").get<std::string>() + "\n";
            }
        }
        return messages;
    }

    void requireClean(const std::string& relativePath, const std::string& type) {
        const std::string found = problems(relativePath, fileUsing(type));
        require(found.empty(), relativePath + ": " + found);
    }

    void requireNotFound(const std::string& relativePath, const std::string& type) {
        const std::string found = problems(relativePath, fileUsing(type));
        require(found.find("cannot find module '" + type + ".mt'") != std::string::npos, relativePath + ": " + found);
    }

    void fileChanged(const std::string& relativePath, int type) {
        session.notify("workspace/didChangeWatchedFiles",
            {{"changes", json::array({json{{"uri", uri(relativePath)}, {"type", type}}})}});
        session.pump();
    }

    json at(const std::string& relativePath, int line, int character) const {
        return {{"textDocument", {{"uri", uri(relativePath)}}}, {"position", {{"line", line}, {"character", character}}}};
    }
};

void registerLookupTests(LspTestHarness& harness) {
    harness.addTest("MYT-756 each file has the nearest .mtproj upwards", []() {
        TempDir dir;
        dir.createFile("a/a.mtproj", project(kLibs));
        dir.createFile("a/inner/b.mtproj", project("<Alias Name=\"@b\" Path=\"src\" />"));
        dir.createFile("a/inner/src/x.mt", "");
        dir.createFile("a/src/deep/x.mt", "");
        dir.createFile("c/x.mt", "");
        const auto rootOf = [&dir](const ProjectConfigProvider& config, const std::string& file) {
            const std::string root = config.configFor(dir.path() + "/" + file)->getProjectRoot();
            return root.empty() ? "" : PathText::toGenericUtf8(
                PathText::toPath(root).lexically_relative(PathText::toPath(dir.path())));
        };
        ProjectConfigProvider config;
        require(!config.loadFromWorkspace(dir.path()), "the workspace folder itself is in no project");
        require(rootOf(config, "a/src/deep/x.mt") == "a", "a file below a, got " + rootOf(config, "a/src/deep/x.mt"));
        require(rootOf(config, "a/inner/src/x.mt") == "a/inner", "a project in a project");
        require(rootOf(config, "c/x.mt").empty(), "a file beside the projects");
        require(!config.configFor(dir.path() + "/c/x.mt")->isLoaded(), "no project, no rules");
        require(config.configFor(dir.path() + "/a/x.mt") == config.configFor(dir.path() + "/a/src/deep/x.mt"),
                "one object for all files of a project");
        require(!config.configFor("Untitled-1.mt")->isLoaded(), "a document without a folder");
    });

    harness.addTest("MYT-756 what a .mtproj names is read below the project and the workspace only", []() {
        TempDir dir;
        dir.createFile("ws/app/app.mtproj", project(
            "<SearchPath>libs</SearchPath><SearchPath>../shared</SearchPath>"
            "<SearchPath>../../ws-other</SearchPath><Alias Name=\"@out\" Path=\"../../outside\" />"));
        dir.createFile("ws/app/src/x.mt", "");
        const auto pathsWith = [&dir](const std::string& workspace) {
            ProjectConfigProvider config;
            config.loadFromWorkspace(dir.path() + "/" + workspace);
            const auto rules = config.configFor(dir.path() + "/ws/app/src/x.mt");
            require(rules->ignoredOutsidePaths() && rules->getAliases().empty(), "@out is outside of both");
            std::string names;
            for (const auto& path : rules->getSearchPaths()) {
                names += PathText::toUtf8(PathText::toPath(path).filename()) + " ";
            }
            return names;
        };
        require(pathsWith("ws") == "libs shared ", "workspace above the project: " + pathsWith("ws"));
        require(pathsWith("ws/app/src") == "libs ", "workspace inside the project: " + pathsWith("ws/app/src"));
    });

    harness.addTest("MYT-756 an import may be in a path that was left out", []() {
        TempDir dir;
        const auto rulesOf = [&dir](const std::string& imports, const std::string& folder) {
            dir.createFile(folder + "/app.mtproj", project(imports));
            return ProjectImports(dir.path() + "/" + folder + "/app.mtproj", "");
        };
        const auto alias = rulesOf("<Alias Name=\"@out\" Path=\"../out\" /><Alias Name=\"@in\" Path=\"in\" />", "a");
        require(alias.mayBeOutside("@out/x.mt") && alias.mayBeOutside("@out"), "@out was left out");
        for (const std::string path : {"@in/x.mt", "@other/x.mt", "@output/x.mt", "x.mt", "./x.mt", ""}) {
            require(!alias.mayBeOutside(path), path + " has nothing to do with @out");
        }
        const auto search = rulesOf("<SearchPath>../out</SearchPath><Alias Name=\"@in\" Path=\"in\" />", "s");
        require(search.mayBeOutside("x.mt") && search.mayBeOutside("@other/x.mt"), "looked for in ../out");
        require(!search.mayBeOutside("@in/x.mt") && !search.mayBeOutside(dir.path() + "/x.mt"), "not looked for there");

        // The .mtproj wins over a package of the same name.
        dir.createFile("p/mt_modules/@lib/mtpkg.json", "{\"name\": \"lib\", \"version\": \"1.0.0\"}\n");
        require(rulesOf("", "p").getAliases().count("@lib") == 1, "precondition: the package has an alias");
        const auto both = rulesOf("<Alias Name=\"@lib\" Path=\"../out\" />", "p");
        require(both.getAliases().empty() && both.mayBeOutside("@lib/x.mt"), "@lib is the one of the .mtproj");
    });
}

void registerServerTests(LspTestHarness& harness) {
    harness.addTest("MYT-756 two projects in one workspace", []() {
        Projects ws;
        ws.writeProject("a", "UtilA");
        ws.writeProject("bb", "UtilB");
        ws.start();
        ws.requireClean("a/src/main.mt", "UtilA");
        ws.requireClean("bb/src/main.mt", "UtilB");
        ws.requireNotFound("bb/src/other.mt", "UtilA");
        ws.requireNotFound("scripts/main.mt", "UtilA");  // in no project
    });

    harness.addTest("MYT-756 a project inside a project", []() {
        Projects ws;
        ws.writeProject("outer", "Outer");
        ws.writeProject("outer/inner", "Inner");
        ws.start();
        ws.requireClean("outer/inner/src/main.mt", "Inner");
        ws.requireNotFound("outer/inner/src/other.mt", "Outer");
        ws.requireClean("outer/src/main.mt", "Outer");
    });

    harness.addTest("MYT-756 a workspace below the .mtproj, and one far above it", []() {
        for (const std::string root : {"app/src", ""}) {
            Projects ws;
            ws.writeProject("app", "Util");
            ws.write("app/src/other.mt", "");
            ws.start(root);
            ws.requireClean("app/src/main.mt", "Util");
        }
    });

    harness.addTest("MYT-756 no error for an import from a path that was left out", []() {
        Projects ws;
        ws.write("shared/Util.mt", "class Util {}\n");
        ws.write("app/app.mtproj", project("<Alias Name=\"@shared\" Path=\"../shared\" />"));
        ws.write("app/src/other.mt", "");
        ws.start("app");
        const std::string found = ws.problems("app/src/main.mt",
            "import { Util } from \"@shared/Util.mt\";\nUtil util = new Util();\n");
        require(found.empty(), "the compiler finds it: " + found);
        ws.requireNotFound("app/src/more.mt", "Util");  // with no alias
    });

    // As the compiler: a program has the rules of the script it starts with.
    harness.addTest("MYT-756 the project of the open file counts for the imports of its imports", []() {
        Projects ws;
        ws.writeProject("a", "UtilA");
        ws.writeProject("b", "UtilB");
        const std::string shared = "import { UtilA } from \"UtilA.mt\";\nclass Shared {}\n";
        ws.write("b/src/Shared.mt", shared);
        ws.start();
        const std::string main =
            "import { Shared } from \"../../b/src/Shared.mt\";\nUtilA a = new UtilA();\nShared s = new Shared();\n";
        for (int round = 0; round < 2; ++round) {
            const std::string file = "a/src/main" + std::to_string(round) + ".mt";
            const std::string found = ws.problems(file, main);
            require(found.empty(), "a's rules find UtilA for b's file: " + found);
            const std::string own = ws.problems("b/src/Shared.mt", shared);
            require(own.find("cannot find module 'UtilA.mt'") != std::string::npos, "b's rules don't: " + own);
        }
    });

    harness.addTest("MYT-756 a .mtproj that comes, changes and goes while the server runs", []() {
        Projects ws;
        ws.write("app/libs/Util.mt", "class Util {}\n");
        ws.start();
        ws.requireNotFound("app/src/main.mt", "Util");
        ws.write("app/app.mtproj", project(kLibs));
        ws.fileChanged("app/app.mtproj", 1);
        require(ws.lastProblems("app/src/main.mt").empty(), "created: " + ws.lastProblems("app/src/main.mt"));
        ws.write("app/app.mtproj", project("<SearchPath>elsewhere</SearchPath>"));
        ws.fileChanged("app/app.mtproj", 2);
        require(!ws.lastProblems("app/src/main.mt").empty(), "without the search path the import is not found");
        ws.write("app/app.mtproj", project(kLibs));
        ws.fileChanged("app/app.mtproj", 2);
        require(ws.lastProblems("app/src/main.mt").empty(), "changed back: " + ws.lastProblems("app/src/main.mt"));
        std::filesystem::remove(PathText::toPath(ws.dir.path() + "/app/app.mtproj"));
        ws.fileChanged("app/app.mtproj", 3);
        require(!ws.lastProblems("app/src/main.mt").empty(), "deleted: the import is not found any more");
    });

    harness.addTest("MYT-756 a broken .mtproj harms its own files only", []() {
        Projects ws;
        ws.writeProject("good", "Util");
        ws.write("broken/app.mtproj", "<Project <<< <SearchPath>libs</Search \xFF\xFE \"");
        ws.write("broken/libs/Util.mt", "class Util {}\n");
        ws.write("folder/app.mtproj/readme.txt", "a folder with the name of a project\n");
        ws.start();
        ws.requireNotFound("broken/src/main.mt", "Util");
        ws.requireNotFound("folder/src/main.mt", "Util");
        ws.requireClean("good/src/main.mt", "Util");
    });

    harness.addTest("MYT-756 the editor and the compiler read the same entries of a .mtproj", []() {
        const std::string alias = "import { Util } from \"@l/Util.mt\";\nUtil util = new Util();\n";
        const std::vector<std::pair<std::string, std::string>> found = {
            {"Path first, single quotes", project("<Alias Path='a&amp;b' Name='@l' />")},
            {"with an end tag, over two lines", project("<Alias Name=\"@l\"\n    Path=\"a&amp;b\"></Alias>")},
            {"behind a byte order mark", "\xEF\xBB\xBF" + project("<Alias Name=\"@l\" Path=\"a&amp;b\" />")},
        };
        for (const auto& [what, text] : found) {
            Projects ws;
            ws.write("app.mtproj", text);
            ws.write("a&b/Util.mt", "class Util {}\n");
            ws.start();
            const std::string problems = ws.problems("src/main.mt", alias);
            require(problems.empty(), what + ": " + problems);
        }
        const std::vector<std::string> notFound = {
            project("<!-- <SearchPath>libs</SearchPath> -->"),
            "<Project Name=\"p\" Version=\"1.0.0\"><SearchPath>libs</SearchPath></Project>\n",  // not in <Imports>
        };
        for (const auto& text : notFound) {
            Projects ws;
            ws.writeProject("", "Util");
            ws.write("app.mtproj", text);
            ws.start();
            ws.requireNotFound("src/main.mt", "Util");
        }
        Projects ws;
        ws.write("app.mtproj", project("<SearchPath>\n    libs\n  </SearchPath>"));
        ws.write("libs/Util.mt", "class Util {}\n");
        ws.start();
        ws.requireClean("src/main.mt", "Util");
    });

    harness.addTest("MYT-756 path completion and the import quick fix in the second project", []() {
        Projects ws;
        ws.write("a/app.mtproj", project("<Alias Name=\"@first\" Path=\"libs\" />"));
        ws.write("a/libs/One.mt", "class One {}\n");
        ws.write("bb/app.mtproj", project("<Alias Name=\"@second\" Path=\"libs\" />"));
        ws.write("bb/libs/Two.mt", "class Two {}\n");
        ws.start();
        ws.problems("bb/src/paths.mt", "import { Two } from \"@\";\n");
        ws.session.request("aliases", "textDocument/completion", ws.at("bb/src/paths.mt", 0, 22));
        const std::string found = ws.problems("bb/src/main.mt", "Two two = new Two();\n");
        require(!found.empty(), "precondition: Two is not imported");
        json diagnostics;
        for (const json& published : ws.session.notifications("textDocument/publishDiagnostics")) {
            if (published.at("uri") == ws.uri("bb/src/main.mt")) diagnostics = published.at("diagnostics");
        }
        // The scan of the workspace runs beside the requests: ask until it knows Two.
        std::string fixes;
        for (int attempt = 0; attempt < 100 && fixes.find("@second/Two.mt") == std::string::npos; ++attempt) {
            const std::string id = "fixes " + std::to_string(attempt);
            ws.session.request(id, "textDocument/codeAction", {{"textDocument", {{"uri", ws.uri("bb/src/main.mt")}}},
                {"range", diagnostics.at(0).at("range")}, {"context", {{"diagnostics", diagnostics}}}});
            ws.session.pump();
            fixes = ws.session.result(id).dump();
        }
        require(fixes.find("@second/Two.mt") != std::string::npos, "expected an import through @second, got " + fixes);
        const std::string aliases = ws.session.result("aliases").dump();
        require(aliases.find("@second/") != std::string::npos && aliases.find("@first/") == std::string::npos,
                "expected the aliases of the second project, got " + aliases);
    });
}

} // namespace

void registerMyt756ProjectConfigTests(LspTestHarness& harness) {
    registerLookupTests(harness);
    registerServerTests(harness);
}

} // namespace mtype::lsp::test
