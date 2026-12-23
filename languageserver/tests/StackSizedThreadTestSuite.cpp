#include "StackSizedThreadTestSuite.hpp"
#include "LspSession.hpp"
#include "TempDir.hpp"
#include "../src/utils/UriUtils.hpp"
#include "../../mType/util/StackSizedThread.hpp"

#include <atomic>
#include <chrono>
#include <future>
#include <memory>
#include <string>
#include <thread>

// The threads the workspace index parses on. A stack that is too small ends
// the test process.

namespace mtype::lsp::test {

namespace {

constexpr std::size_t kMegabyte = 1024 * 1024;

// Uses at least `bytes` of stack.
int useStack(std::size_t bytes) {
    volatile char frame[16 * 1024];
    frame[0] = 1;
    if (bytes <= sizeof(frame)) return frame[0];
    return useStack(bytes - sizeof(frame)) + frame[0];
}

// Accepted by the parser, close to its limits on recursion and tree height.
std::string deepClass(const std::string& name) {
    std::string source = "class " + name + " {\n    public function deep(int a): int {\n        return ";
    for (int i = 0; i < 60; ++i) source += "(";
    source += "a";
    for (int i = 0; i < 60; ++i) source += ")";
    for (int i = 0; i < 700; ++i) source += i % 20 == 0 ? "\n + a" : " + a";
    return source + ";\n    }\n}\n";
}

// Asks until the index has `name`.
bool indexed(LspSession& session, const std::string& name) {
    for (int attempt = 0; attempt < 100; ++attempt) {
        const std::string id = name + std::to_string(attempt);
        session.request(id, "workspace/symbol", {{"query", name}});
        session.pump();
        if (!session.result(id).empty()) return true;
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
    }
    return false;
}

} // namespace

void StackSizedThreadTestSuite::registerTests(LspTestHarness& harness) {

    harness.addTest("a thread has the stack it was given", []() {
        int frames = 0;
        util::StackSizedThread(16 * kMegabyte, [&frames]() { frames = useStack(12 * kMegabyte); }).join();
        require(frames == 12 * 64, "got " + std::to_string(frames) + " frames");
    });

    harness.addTest("join waits until what the thread held is released", []() {
        auto held = std::make_shared<int>(1);
        util::StackSizedThread thread(kMegabyte, [held]() {
            std::this_thread::sleep_for(std::chrono::milliseconds(20));
        });
        thread.join();
        require(held.use_count() == 1, "the thread still holds its body");
        thread.join();  // a second one does nothing
    });

    harness.addTest("destruction and assignment join, a detached thread runs on", []() {
        std::atomic<int> ended{0};
        const auto work = [&ended]() {
            std::this_thread::sleep_for(std::chrono::milliseconds(20));
            ++ended;
        };
        {
            util::StackSizedThread thread(kMegabyte, work);
            thread = util::StackSizedThread(kMegabyte, work);
            require(ended >= 1, "assignment joins the thread it replaces");
        }
        require(ended == 2, "destruction joins");

        std::promise<void> release;
        auto done = std::make_shared<std::promise<void>>();
        auto finished = done->get_future();
        util::StackSizedThread(kMegabyte, [go = release.get_future().share(), done]() {
            go.wait();
            done->set_value();
        }).detach();
        release.set_value();
        require(finished.wait_for(std::chrono::seconds(10)) == std::future_status::ready, "a detached thread runs");
    });

    harness.addTest("the workspace scan and a reindex parse the deepest sources", []() {
        TempDir dir;
        dir.createFile("Scanned.mt", deepClass("Scanned"));
        LspSession session;
        session.initialize({{"rootUri", UriUtils::filePathToUri(dir.path())}, {"capabilities", json::object()}});
        require(indexed(session, "Scanned"), "the scan indexes the file");

        const std::string uri = UriUtils::filePathToUri(dir.path() + "/Edited.mt");
        session.open(uri, "class Edited {}\n");
        session.change(uri, deepClass("Reindexed"), 2);
        require(indexed(session, "Reindexed"), "the reindex after an edit finds the class");
    });
}

} // namespace mtype::lsp::test
