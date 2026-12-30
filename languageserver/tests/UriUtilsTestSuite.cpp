#include "UriUtilsTestSuite.hpp"
#include "../src/utils/PathText.hpp"
#include "../src/utils/UriUtils.hpp"

namespace mtype::lsp::test {

void UriUtilsTestSuite::registerTests(LspTestHarness& harness) {

    harness.addTest("urlDecode: %20 becomes space", []() {
        require(UriUtils::urlDecode("hello%20world") == "hello world",
            "expected 'hello world'");
    });

    harness.addTest("urlDecode: %3A becomes colon", []() {
        require(UriUtils::urlDecode("C%3A/foo") == "C:/foo",
            "expected 'C:/foo'");
    });

    // MYT-426 — file URIs aren't form-encoded: `+` is a literal plus (Java's
    // Path.toUri leaves it raw), and a space is always %20.
    harness.addTest("urlDecode: + is a literal plus", []() {
        require(UriUtils::urlDecode("hello+world") == "hello+world",
            "expected 'hello+world'");
    });

    harness.addTest("MYT-426 uriToFilePath keeps + in a file name", []() {
        const std::string result = UriUtils::uriToFilePath("file:///C:/ws/a+b.mt");
        require(result == "C:/ws/a+b.mt", "expected 'C:/ws/a+b.mt', got '" + result + "'");
    });

    harness.addTest("MYT-426 canonicalFileUri is stable for a + in a file name", []() {
        const std::string uri = "file:///C:/ws/a+b.mt";
        const std::string canonical = UriUtils::canonicalFileUri(uri);
        require(canonical == uri, "expected '" + uri + "', got '" + canonical + "'");
        require(UriUtils::canonicalFileUri(canonical) == canonical, "canonicalFileUri is idempotent");
    });

    harness.addTest("urlDecode: passthrough for normal characters", []() {
        require(UriUtils::urlDecode("normal") == "normal",
            "expected passthrough");
    });

    harness.addTest("uriToFilePath: Windows drive letter", []() {
        std::string result = UriUtils::uriToFilePath("file:///C:/Users/foo/bar.mt");
        require(result == "C:/Users/foo/bar.mt",
            "expected 'C:/Users/foo/bar.mt', got '" + result + "'");
    });

    harness.addTest("uriToFilePath: percent-encoded path", []() {
        std::string result = UriUtils::uriToFilePath("file:///C:/my%20project/test.mt");
        require(result == "C:/my project/test.mt",
            "expected decoded path, got '" + result + "'");
    });

    harness.addTest("filePathToUri: Windows path", []() {
        std::string result = UriUtils::filePathToUri("C:/Users/foo/bar.mt");
        require(result == "file:///C:/Users/foo/bar.mt",
            "expected 'file:///C:/Users/foo/bar.mt', got '" + result + "'");
    });

    harness.addTest("filePathToUri: encodes space and special chars", []() {
        std::string result = UriUtils::filePathToUri("C:/my project/test#1.mt");
        require(result.find("%20") != std::string::npos, "space should be encoded");
        require(result.find("%23") != std::string::npos, "# should be encoded");
    });

    harness.addTest("filePathToUri: encodes non-ASCII characters as their UTF-8 bytes", []() {
        const std::string path = "C:/caf\xC3\xA9/\xE6\x97\xA5.mt";
        const std::string uri = UriUtils::filePathToUri(path);
        require(uri == "file:///C:/caf%C3%A9/%E6%97%A5.mt", "got '" + uri + "'");
        require(UriUtils::uriToFilePath(uri) == path, "roundtrip, got '" + UriUtils::uriToFilePath(uri) + "'");
    });

    harness.addTest("PathText: UTF-8 text survives the filesystem path", []() {
        const std::string text = "caf\xC3\xA9/\xE6\x97\xA5\xF0\x9F\x98\x80.mt";
        require(PathText::toGenericUtf8(PathText::toPath(text)) == text, "roundtrip");
        // Latin-1 bytes: no such file, and no exception.
        std::error_code ec;
        require(!std::filesystem::exists(PathText::toPath("caf\xE9.mt"), ec), "names no file");
    });

    harness.addTest("filePathToUri: normalizes backslashes", []() {
        std::string result = UriUtils::filePathToUri("C:\\Users\\foo\\bar.mt");
        require(result.find('\\') == std::string::npos, "backslashes should be normalized");
        require(result == "file:///C:/Users/foo/bar.mt",
            "expected normalized URI, got '" + result + "'");
    });

    harness.addTest("filePathToUri: empty path returns empty", []() {
        require(UriUtils::filePathToUri("").empty(), "empty path should return empty URI");
    });

    // The POSIX form of a `file://` URI carries the path's leading `/`
    // as the third slash (file:///tmp/x = "file://" + "/tmp/x"). An
    // earlier version stripped `file:///` wholesale, which ate the
    // leading slash and left a relative-looking path — the LSP's
    // mt_modules alias auto-import test on Linux/Mac fell back to a
    // relative import because of it. These guard the roundtrip.

    harness.addTest("uriToFilePath: POSIX absolute path keeps leading slash", []() {
        std::string result = UriUtils::uriToFilePath("file:///home/user/file.mt");
        require(result == "/home/user/file.mt",
            "expected '/home/user/file.mt', got '" + result + "'");
    });

    harness.addTest("filePathToUri: POSIX absolute path", []() {
        std::string result = UriUtils::filePathToUri("/home/user/file.mt");
        require(result == "file:///home/user/file.mt",
            "expected 'file:///home/user/file.mt', got '" + result + "'");
    });

    harness.addTest("URI roundtrip: POSIX absolute path", []() {
        const std::string original = "/var/folders/zz/test/file.mt";
        std::string roundtrip = UriUtils::uriToFilePath(
            UriUtils::filePathToUri(original));
        require(roundtrip == original,
            "POSIX roundtrip should preserve the path, got '" + roundtrip + "'");
    });

    harness.addTest("URI roundtrip: Windows drive letter path", []() {
        const std::string original = "C:/Users/foo/bar.mt";
        std::string roundtrip = UriUtils::uriToFilePath(
            UriUtils::filePathToUri(original));
        require(roundtrip == original,
            "Windows roundtrip should preserve the path, got '" + roundtrip + "'");
    });

    // MYT-432 — the workspace index keys every file by one spelling, so a
    // VS Code `c%3A` URI and the path-derived `c:` URI are the same entry.
    harness.addTest("canonicalFileUri: encoded drive colon matches the path-derived form", []() {
        const std::string fromVsCode = UriUtils::canonicalFileUri("file:///c%3A/ws/Foo.mt");
        const std::string fromPath = UriUtils::filePathToUri("c:/ws/Foo.mt");
        require(fromVsCode == fromPath,
            "expected '" + fromPath + "', got '" + fromVsCode + "'");
        require(fromVsCode == "file:///c:/ws/Foo.mt", "unexpected canonical form '" + fromVsCode + "'");
    });

    harness.addTest("canonicalFileUri: canonical URIs are unchanged", []() {
        for (const std::string uri : {std::string("file:///C:/Users/foo/bar.mt"),
                                      std::string("file:///home/user/file.mt"),
                                      std::string("file:///C:/my%20project/test.mt"),
                                      std::string("file:///lib/Foo.mt")}) {
            const std::string canonical = UriUtils::canonicalFileUri(uri);
            require(canonical == uri, "expected '" + uri + "' unchanged, got '" + canonical + "'");
        }
    });
}

} // namespace mtype::lsp::test
