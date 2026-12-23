#include "MtFileWalkerTestSuite.hpp"
#include "../src/utils/MtFileWalker.hpp"
#include "TempDir.hpp"

#include <algorithm>

namespace mtype::lsp::test {

void MtFileWalkerTestSuite::registerTests(LspTestHarness& harness) {

    harness.addTest("finds .mt files in root directory", []() {
        TempDir tmpDir;
        tmpDir.createFile("foo.mt", "class Foo {}");
        tmpDir.createFile("bar.mt", "class Bar {}");
        tmpDir.createFile("readme.txt", "not a source file");

        auto files = utils::MtFileWalker::findMtFiles(tmpDir.path());

        require(files.size() >= 2, "expected at least 2 .mt files, got "
            + std::to_string(files.size()));

        bool foundFoo = false, foundBar = false;
        for (const auto& f : files) {
            if (f.find("foo.mt") != std::string::npos) foundFoo = true;
            if (f.find("bar.mt") != std::string::npos) foundBar = true;
        }
        require(foundFoo, "expected foo.mt");
        require(foundBar, "expected bar.mt");
    });

    harness.addTest("recursively finds .mt files in subdirectories", []() {
        TempDir tmpDir;
        tmpDir.createFile("root.mt", "class Root {}");
        tmpDir.createFile("sub/nested.mt", "class Nested {}");
        tmpDir.createFile("sub/deep/deep.mt", "class Deep {}");

        auto files = utils::MtFileWalker::findMtFiles(tmpDir.path());

        require(files.size() >= 3, "expected at least 3 .mt files, got "
            + std::to_string(files.size()));
    });

    harness.addTest("skips hidden directories", []() {
        TempDir tmpDir;
        tmpDir.createFile("visible.mt", "class Visible {}");
        tmpDir.createFile(".hidden/secret.mt", "class Secret {}");

        auto files = utils::MtFileWalker::findMtFiles(tmpDir.path());

        bool foundHidden = false;
        for (const auto& f : files) {
            if (f.find("secret.mt") != std::string::npos) foundHidden = true;
        }
        require(!foundHidden, "should skip files in hidden directories");
    });

    harness.addTest("skips node_modules", []() {
        TempDir tmpDir;
        tmpDir.createFile("src.mt", "class Src {}");
        tmpDir.createFile("node_modules/dep.mt", "class Dep {}");

        auto files = utils::MtFileWalker::findMtFiles(tmpDir.path());

        bool foundNodeModules = false;
        for (const auto& f : files) {
            if (f.find("node_modules") != std::string::npos) foundNodeModules = true;
        }
        require(!foundNodeModules, "should skip node_modules directory");
    });

    harness.addTest("skips bin and build directories", []() {
        TempDir tmpDir;
        tmpDir.createFile("src.mt", "class Src {}");
        tmpDir.createFile("bin/output.mt", "class Output {}");
        tmpDir.createFile("build/gen.mt", "class Gen {}");

        // By file: the workspace itself may lie below a folder of that name.
        const auto files = utils::MtFileWalker::findMtFiles(tmpDir.path());
        require(files.size() == 1 && PathText::toPath(files[0]).filename() == "src.mt",
            "only src.mt should be found, got " + std::to_string(files.size()) + " files");
    });

    harness.addTest("a workspace below a folder called build is scanned", []() {
        TempDir tmpDir;
        tmpDir.createFile("build/bin/.cache/project/src.mt", "class Src {}");
        tmpDir.createFile("build/bin/.cache/project/build/gen.mt", "class Gen {}");
        const fs::path root = PathText::toPath(tmpDir.path()) / "build" / "bin" / ".cache" / "project";
        const std::string workspace = PathText::toUtf8(root);

        const auto files = utils::MtFileWalker::findMtFiles(workspace);
        require(files.size() == 1 && PathText::toPath(files[0]).filename() == "src.mt",
            "only src.mt should be found, got " + std::to_string(files.size()) + " files");
        require(utils::MtFileWalker::isWorkspaceFile(workspace, PathText::toUtf8(root / "src.mt")),
            "src.mt is a workspace file");
        require(!utils::MtFileWalker::isWorkspaceFile(workspace, PathText::toUtf8(root / "build" / "gen.mt")),
            "build/gen.mt is not");
    });

    harness.addTest("results are sorted", []() {
        TempDir tmpDir;
        tmpDir.createFile("z.mt", "class Z {}");
        tmpDir.createFile("a.mt", "class A {}");
        tmpDir.createFile("m.mt", "class M {}");

        auto files = utils::MtFileWalker::findMtFiles(tmpDir.path());
        require(files.size() >= 3, "expected at least 3 files");

        // Normalize paths (backslash → forward slash) before comparing,
        // since std::sort on mixed separators is platform-dependent.
        auto normalize = [](const std::string& p) {
            std::string n = p;
            for (char& c : n) { if (c == '\\') c = '/'; }
            return n;
        };
        for (size_t i = 1; i < files.size(); ++i) {
            require(normalize(files[i - 1]) <= normalize(files[i]),
                "results should be sorted");
        }
    });

    harness.addTest("nonexistent root returns empty", []() {
        auto files = utils::MtFileWalker::findMtFiles("C:/nonexistent/path/12345");
        require(files.empty(), "expected empty for nonexistent root");
    });

    harness.addTest("isWorkspaceFile accepts files the scan would index", []() {
        TempDir tmpDir;
        tmpDir.createFile("top.mt", "class Top {}");
        tmpDir.createFile("sub/deep/nested.mt", "class Nested {}");
        const fs::path root(tmpDir.path());

        require(utils::MtFileWalker::isWorkspaceFile(tmpDir.path(), (root / "top.mt").string()),
            "a root-level .mt file is a workspace file");
        require(utils::MtFileWalker::isWorkspaceFile(tmpDir.path(),
                (root / "sub" / "deep" / "nested.mt").string()),
            "a nested .mt file is a workspace file");
    });

    harness.addTest("isWorkspaceFile rejects files the scan would skip", []() {
        TempDir tmpDir;
        tmpDir.createFile("bin/out.mt", "class Out {}");
        tmpDir.createFile(".hidden/secret.mt", "class Secret {}");
        tmpDir.createFile("notes.txt", "not source");
        TempDir other;
        other.createFile("away.mt", "class Away {}");
        const fs::path root(tmpDir.path());
        const std::string r = tmpDir.path();

        require(!utils::MtFileWalker::isWorkspaceFile(r, (root / "bin" / "out.mt").string()),
            "files under bin/ are skipped by the scan");
        require(!utils::MtFileWalker::isWorkspaceFile(r, (root / ".hidden" / "secret.mt").string()),
            "files under hidden folders are skipped by the scan");
        require(!utils::MtFileWalker::isWorkspaceFile(r, (root / "notes.txt").string()),
            "only .mt files count");
        require(!utils::MtFileWalker::isWorkspaceFile(r, (root / "missing.mt").string()),
            "a file that does not exist is not a workspace file");
        require(!utils::MtFileWalker::isWorkspaceFile(r,
                (fs::path(other.path()) / "away.mt").string()),
            "a file outside the root is not a workspace file");
        require(!utils::MtFileWalker::isWorkspaceFile("", (root / "notes.txt").string()),
            "no root means nothing is a workspace file");
    });
}

} // namespace mtype::lsp::test
