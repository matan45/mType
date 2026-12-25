#include "ProtocolTestSuite.hpp"
#include "LspSession.hpp"
#include "NavigationFixture.hpp"
#include "../src/utils/TokenOffsets.hpp"
#include "../src/utils/UriUtils.hpp"

#include <algorithm>
#include <string>
#include <utility>
#include <vector>

// MYT-756: the protocol counts a column in UTF-16 units, the server in bytes.

namespace mtype::lsp::test {

namespace {

// e with an acute accent: 1 unit, 2 bytes. A dog: 2 units, 4 bytes.
const std::string kText = "\xC3\xA9 \xF0\x9F\x90\x95";
const std::string kDog = "class Dog {\n    public function bark(): int { return 1; }\n}\n";
const std::string kMain = "import { Dog } from \"./Dog.mt\";\n"
    "string s = \"" + kText + "\"; Dog d = new Dog();\n"           // 1: Dog 19-22, d 23, Dog 31-34
    "/* " + kText + " */ print(d.bark());\n"                       // 2: print 11, d 17, bark 19-23
    "print(\"" + kText + "\" + missing);\n";                      // 3: missing 15-22

struct ColumnWorkspace {
    TempDir dir;
    LspSession session;
    std::string main;
    int requests = 0;

    explicit ColumnWorkspace(const std::string& text = kMain) {
        dir.createFile("Dog.mt", kDog);
        dir.createFile("closed.mt", "import { Dog } from \"./Dog.mt\";\n"
            "function walk(Dog dog): int { string s = \"" + kText + "\"; return dog.bark(); }\n");  // bark 60-64
        dir.createFile("main.mt", text);
        main = uriOf("main.mt");
        session.initialize({{"rootUri", UriUtils::filePathToUri(dir.path())}, {"capabilities", json::object()}});
        session.open(main, text);
        session.pump();
    }

    std::string uriOf(const std::string& file) const { return UriUtils::filePathToUri(dir.path() + "/" + file); }

    json ask(const std::string& method, json params) {
        const std::string id = method + " " + std::to_string(++requests);
        session.request(id, method, params);
        session.pump();
        return session.result(id);
    }

    json at(int line, int character, const json& more = json::object()) const {
        json params = {{"textDocument", {{"uri", main}}}, {"position", {{"line", line}, {"character", character}}}};
        params.update(more);
        return params;
    }
};

std::string text(const json& range) {
    const json& from = range.at("start");
    return from.at("line").dump() + ":" + from.at("character").dump() + "-" + range.at("end").at("character").dump();
}

std::string fileOf(const std::string& uri) { return uri.substr(uri.rfind('/') + 1); }

std::vector<std::string> places(const json& locations) {
    std::vector<std::string> found;
    for (const json& location : locations) {
        found.push_back(fileOf(location.at("uri").get<std::string>()) + ":" + text(location.at("range")));
    }
    return found;
}

void requireText(const std::string& actual, const std::string& expected) {
    require(actual == expected, "expected " + expected + ", got " + actual);
}

} // namespace

void ProtocolTestSuite::registerColumnTests(LspTestHarness& harness) {

    harness.addTest("MYT-756 a click behind non-ASCII text finds the name under it", []() {
        ColumnWorkspace ws;
        for (const int column : {19, 21, 31, 33}) {
            const json place = ws.ask("textDocument/definition", ws.at(1, column));
            requireText(fileOf(place.at("uri").get<std::string>()), "Dog.mt");
        }
        require(ws.ask("textDocument/hover", ws.at(2, 22)).dump().find("bark") != std::string::npos, "hover on bark");
        requireText(text(ws.ask("textDocument/prepareRename", ws.at(2, 17))), "2:17-18");
    });

    harness.addTest("MYT-756 references and renames count UTF-16 units, in closed files too", []() {
        ColumnWorkspace ws;
        const json declared = {{"context", {{"includeDeclaration", false}}}};
        requireSameSet(places(ws.ask("textDocument/references", ws.at(2, 20, declared))),
                       {"main.mt:2:19-23", "closed.mt:1:60-64"}, "bark");

        const json changes = ws.ask("textDocument/rename", ws.at(1, 32, {{"newName", "Hound"}})).at("changes");
        std::vector<std::string> edits;
        for (const auto& [uri, ofFile] : changes.items()) {
            for (const json& edit : ofFile) edits.push_back(fileOf(uri) + ":" + text(edit.at("range")));
        }
        requireSameSet(edits, {"Dog.mt:0:6-9", "main.mt:0:9-12", "main.mt:1:19-22", "main.mt:1:31-34",
                               "closed.mt:0:9-12", "closed.mt:1:14-17"}, "Dog");
    });

    harness.addTest("MYT-756 the ranges of an incoming call count in the caller's file", []() {
        ColumnWorkspace ws;
        const json item = ws.ask("textDocument/prepareCallHierarchy", ws.at(2, 20)).at(0);
        requireText(text(item.at("selectionRange")), "1:20-24");
        std::vector<std::string> calls;
        const json callers = ws.ask("callHierarchy/incomingCalls", {{"item", item}});
        for (const json& call : callers) {
            const std::string file = fileOf(call.at("from").at("uri").get<std::string>());
            for (const json& range : call.at("fromRanges")) calls.push_back(file + ":" + text(range));
        }
        requireSameSet(calls, {"closed.mt:1:60-64"}, "bark");  // the call in main.mt has no function around it
        const json called = ws.ask("callHierarchy/outgoingCalls", {{"item", callers.at(0).at("from")}}).at(0);
        requireText(fileOf(called.at("to").at("uri").get<std::string>()), "Dog.mt");
        requireText(text(called.at("fromRanges").at(0)), "1:60-64");
    });

    harness.addTest("MYT-756 the places in the command of a code lens", []() {
        ColumnWorkspace ws("string s = \"" + kText + "\"; class Cat {}\n/* " + kText + " */ Cat c = new Cat();\n");
        const json lenses = ws.ask("textDocument/codeLens", {{"textDocument", {{"uri", ws.main}}}});
        require(lenses.size() == 1, "expected the lens of Cat, got " + lenses.dump());
        const json& arguments = lenses[0].at("command").at("arguments");
        require(arguments.at(1).at("character") == 25, "the class, got " + arguments.dump());
        requireSameSet(places(arguments.at(2)), {"main.mt:1:11-14", "main.mt:1:23-26"}, "its uses");
    });

    harness.addTest("MYT-756 diagnostics, and the edits that travel in them", []() {
        ColumnWorkspace ws("string s = \"" + kText + "\"; int unused = 1;\nprint(s);\n");  // unused 23
        const json published = ws.session.notifications("textDocument/publishDiagnostics").back().at("diagnostics");
        require(published.size() == 1, "expected the unused variable, got " + published.dump());
        requireText(text(published[0].at("range")), "0:23-24");
        const json actions = ws.ask("textDocument/codeAction", {{"textDocument", {{"uri", ws.main}}},
            {"range", published[0].at("range")}, {"context", {{"diagnostics", published}}}});
        require(actions.size() == 1, "expected the rename to _unused, got " + actions.dump());
        requireText(text(actions[0].at("edit").at("changes").at(ws.main).at(0).at("range")), "0:23-23");
        require(actions[0].at("diagnostics") == published, "the diagnostic comes back as it was sent");
    });

    harness.addTest("MYT-756 semantic tokens count UTF-16 units", []() {
        ColumnWorkspace ws;
        const json data = ws.ask("textDocument/semanticTokens/full", {{"textDocument", {{"uri", ws.main}}}}).at("data");
        std::vector<std::string> classes;
        int line = 0;
        int start = 0;
        for (std::size_t i = 0; i + 4 < data.size(); i += 5) {
            if (data[i].get<int>() != 0) start = 0;
            line += data[i].get<int>();
            start += data[i + 1].get<int>();
            const std::string place = std::to_string(start) + "-" + std::to_string(start + data[i + 2].get<int>());
            if (line == 1 && start >= 11) classes.push_back(place);
        }
        const auto has = [&classes](const std::string& place) {
            return std::find(classes.begin(), classes.end(), place) != classes.end();
        };
        require(has("11-17") && has("19-22") && has("31-34"), "the string and both Dog, got " + joinedList(classes));
    });

    harness.addTest("MYT-756 columns between bytes and UTF-16 units", []() {
        const std::string source = "ab\n" + kText + "x\n";  // line 1: units 0, 1, 2-3, 4; bytes 0, 2, 3, 7
        const utils::TokenOffsets offsets(source);
        const std::vector<std::pair<int, int>> bytesOfUnits = {{0, 0}, {1, 2}, {2, 3}, {4, 7}, {5, 8}, {7, 10}};
        for (const auto& [units, bytes] : bytesOfUnits) {
            const int toBytes = offsets.fromUtf16({1, units}).character;
            const int toUnits = offsets.toUtf16({1, bytes}).character;
            require(toBytes == bytes && toUnits == units, std::to_string(units) + " units: "
                + std::to_string(toBytes) + " bytes, back to " + std::to_string(toUnits));
        }
        require(offsets.fromUtf16({1, 3}).character == 7, "within the dog: behind it");
        for (const Position same : {Position{0, 1}, Position{0, 9}, Position{7, 3}, Position{1, -1}, Position{-1, 2}}) {
            require(offsets.fromUtf16(same).character == same.character
                && offsets.toUtf16(same).character == same.character, "column " + std::to_string(same.character));
        }
    });
}

} // namespace mtype::lsp::test
