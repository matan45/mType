#include "ProtocolTestSuite.hpp"
#include "LspSession.hpp"
#include "TempDir.hpp"
#include "../src/utils/UriUtils.hpp"

#include <chrono>
#include <thread>

// Files and folders with non-ASCII names. On Windows their paths were read in
// the ANSI code page, so such a workspace was not indexed and its imports not
// found. The names below fit no single code page.

namespace mtype::lsp::test {

namespace {

const std::string kFolder = "caf\xC3\xA9 \xE6\x97\xA5\xE6\x9C\xAC";       // "cafe" with an acute accent, "Japan"
const std::string kFile = "Gr\xC3\xB6\xC3\x9F" "e\xE5\x9E\x8B.mt";         // German "size", a CJK letter
const std::string kFolderInUri = "/caf%C3%A9%20%E6%97%A5%E6%9C%AC/";
const std::string kFileInUri = "Gr%C3%B6%C3%9Fe%E5%9E%8B.mt";
const std::string kSize = "class Size {\n    public function width(): int { return 1; }\n}\n";

bool endsWith(const std::string& text, const std::string& suffix) {
    return text.size() >= suffix.size() && text.compare(text.size() - suffix.size(), suffix.size(), suffix) == 0;
}

// The workspace <temp>/kFolder with the class Size in kFile.
struct UnicodeWorkspace {
    TempDir dir;
    LspSession session;
    int requests = 0;

    UnicodeWorkspace() { dir.createFile(kFolder + "/" + kFile, kSize); }

    // As an editor spells it: percent-encoded, with VS Code's `%3A`.
    std::string uri(const std::string& relativePath = "") const {
        std::string text = UriUtils::filePathToUri(dir.path() + "/" + kFolder + relativePath);
        const std::size_t colon = text.find(':', 5);
        if (colon != std::string::npos) text.replace(colon, 1, "%3A");
        return text;
    }

    void start() { session.initialize({{"rootUri", uri()}, {"capabilities", json::object()}}); }

    // Asks until the background scan has found something.
    json symbols(const std::string& query) {
        json found = json::array();
        for (int attempt = 0; attempt < 100 && found.empty(); ++attempt) {
            const std::string id = "symbols " + std::to_string(++requests);
            session.request(id, "workspace/symbol", {{"query", query}});
            session.pump();
            found = session.result(id);
            if (found.empty()) std::this_thread::sleep_for(std::chrono::milliseconds(50));
        }
        return found;
    }

    json at(const std::string& documentUri, int line, int character) const {
        return {{"textDocument", {{"uri", documentUri}}}, {"position", {{"line", line}, {"character", character}}}};
    }
};

void requireSizeUri(const std::string& uri) {
    require(endsWith(uri, kFolderInUri + kFileInUri), "expected the file's encoded URI, got " + uri);
}

void requireNoDiagnostics(const LspSession& session) {
    for (const json& published : session.notifications("textDocument/publishDiagnostics")) {
        require(published.at("diagnostics").empty(), "expected no diagnostics, got " + published.dump());
    }
}

} // namespace

void ProtocolTestSuite::registerPathTests(LspTestHarness& harness) {

    harness.addTest("a non-ASCII workspace folder and file name are indexed", []() {
        UnicodeWorkspace ws;
        ws.start();
        const json symbols = ws.symbols("Size");
        require(symbols.size() == 1, "expected one symbol, got " + symbols.dump());
        requireSizeUri(symbols[0].at("location").at("uri"));
    });

    harness.addTest("a file opened under its non-ASCII URI is not indexed twice", []() {
        UnicodeWorkspace ws;
        ws.start();
        ws.symbols("Size");
        ws.session.open(ws.uri("/" + kFile), kSize + "class Extra {}\n");
        require(ws.symbols("Extra").size() == 1, "the open buffer is indexed");
        const json symbols = ws.symbols("Size");
        require(symbols.size() == 1, "one file, one entry, got " + symbols.dump());
    });

    harness.addTest("an import of a non-ASCII file resolves, and its definition URI round-trips", []() {
        UnicodeWorkspace ws;
        ws.start();
        const std::string mainUri = ws.uri("/main.mt");
        ws.session.open(mainUri, "import {Size} from \"./" + kFile + "\";\nSize s = new Size();\nint w = s.width();\n");
        ws.session.request("type", "textDocument/definition", ws.at(mainUri, 1, 1));
        ws.session.request("method", "textDocument/definition", ws.at(mainUri, 2, 11));
        ws.session.pump();
        requireNoDiagnostics(ws.session);

        for (const std::string id : {"type", "method"}) {
            json target = ws.session.result(id);
            if (target.is_array()) {
                require(target.size() == 1, "expected one location, got " + target.dump());
                target = target[0];
            }
            requireSizeUri(target.at("uri"));
        }

        // The client opens what it was given: the same document again.
        json type = ws.session.result("type");
        const std::string returned = (type.is_array() ? type[0] : type).at("uri");
        ws.session.open(returned, kSize);
        ws.session.request("outline", "textDocument/documentSymbol", {{"textDocument", {{"uri", returned}}}});
        json references = ws.at(returned, 0, 7);
        references["context"] = {{"includeDeclaration", false}};
        ws.session.request("references", "textDocument/references", references);
        ws.session.pump();
        require(ws.session.result("outline").size() == 1, "outline of the returned URI");
        const json found = ws.session.result("references");
        require(!found.empty(), "the import and the uses in main.mt");
        for (const json& reference : found) {
            require(reference.at("uri") == mainUri, "got " + reference.dump());
        }
    });

    harness.addTest("an import of a missing non-ASCII file is reported", []() {
        UnicodeWorkspace ws;
        ws.start();
        ws.session.open(ws.uri("/main.mt"), "import {Size} from \"./\xC3\xA9.mt\";\n");
        ws.session.pump();
        const auto published = ws.session.notifications("textDocument/publishDiagnostics");
        require(published.size() == 1 && published[0].dump().find("cannot find module") != std::string::npos,
            "got " + json(published).dump());
    });

    harness.addTest("a .mtproj alias and search path with non-ASCII folders resolve", []() {
        const std::string library = "\xC3\x9C" "bung";  // German "exercise"
        UnicodeWorkspace ws;
        ws.dir.createFile(kFolder + "/app.mtproj", "<Project><Imports>\n<SearchPath>" + library + "</SearchPath>\n"
            "<Alias Name=\"@lib\" Path=\"" + library + "\" />\n</Imports></Project>\n");
        ws.dir.createFile(kFolder + "/" + library + "/" + kFile, "class Inner {}\n");
        ws.dir.createFile(kFolder + "/" + library + "/Other.mt", "class Other {}\n");
        ws.start();
        const std::string mainUri = ws.uri("/main.mt");
        ws.session.open(mainUri, "import {Inner} from \"@lib/" + kFile + "\";\nimport {Other} from \"Other.mt\";\n"
            "Inner a = new Inner();\nOther b = new Other();\n");
        ws.session.request("alias", "textDocument/definition", ws.at(mainUri, 2, 1));
        ws.session.pump();
        requireNoDiagnostics(ws.session);
        const std::string target = ws.session.result("alias").dump();
        require(target.find("%C3%9Cbung/" + kFileInUri) != std::string::npos, "got " + target);
    });

    harness.addTest("a package in mt_modules under a non-ASCII workspace resolves", []() {
        UnicodeWorkspace ws;
        ws.dir.createFile(kFolder + "/app.mtproj", "<Project Name=\"app\" Version=\"1.0.0\">\n</Project>\n");
        const std::string package = kFolder + "/mt_modules/@shapes/";
        ws.dir.createFile(package + "mtpkg.json", R"({"name": "shapes", "version": "1.0.0", "sourceDir": "src"})");
        ws.dir.createFile(package + "src/" + kFile, "class Shape {}\n");
        ws.start();
        const std::string mainUri = ws.uri("/main.mt");
        ws.session.open(mainUri, "import {Shape} from \"@shapes/" + kFile + "\";\nShape s = new Shape();\n");
        ws.session.request("package", "textDocument/definition", ws.at(mainUri, 1, 1));
        ws.session.pump();
        requireNoDiagnostics(ws.session);
        const std::string target = ws.session.result("package").dump();
        require(target.find("shapes/src/" + kFileInUri) != std::string::npos, "got " + target);
    });

    harness.addTest("import path completion lists non-ASCII names", []() {
        UnicodeWorkspace ws;
        ws.start();
        const std::string mainUri = ws.uri("/main.mt");
        ws.session.open(mainUri, "import {Size} from \"./\";\n");
        ws.session.request("paths", "textDocument/completion", ws.at(mainUri, 0, 22));
        ws.session.pump();
        const json items = ws.session.result("paths");
        require(items.dump().find(kFile) != std::string::npos, "got " + items.dump());
    });

    harness.addTest("the add-import quick fix spells a non-ASCII path as text", []() {
        UnicodeWorkspace ws;
        ws.start();
        ws.symbols("Size");
        const std::string mainUri = ws.uri("/main.mt");
        ws.session.open(mainUri, "Size s = new Size();\n");
        ws.session.pump();
        const json diagnostics = ws.session.notifications("textDocument/publishDiagnostics").back().at("diagnostics");
        require(!diagnostics.empty(), "Size is not imported");
        ws.session.request("fix", "textDocument/codeAction", {{"textDocument", {{"uri", mainUri}}},
            {"range", diagnostics[0].at("range")}, {"context", {{"diagnostics", diagnostics}}}});
        ws.session.pump();
        const json fixes = ws.session.result("fix");
        require(fixes.dump().find(kFile) != std::string::npos, "got " + fixes.dump());
    });
}

} // namespace mtype::lsp::test
