#include "src/MTypeLanguageServer.hpp"
#include "version/Version.hpp"
#include <cstdlib>
#include <iostream>
#include <string>

#ifdef _WIN32
#include <io.h>
#include <fcntl.h>
#endif

namespace {

// Ends the process at once: the server's reading thread may still wait for
// stdin, and the cleanup of a normal exit would wait for that.
[[noreturn]] void fail(const char* reason) {
    std::cerr << "Fatal error: " << reason << std::endl;
    std::_Exit(1);
}

} // namespace

int main(int argc, char* argv[]) {
    if (argc >= 2) {
        std::string arg = argv[1];
        if (arg == "--version" || arg == "-v") {
            std::cout << "mtype-language-server " << mType::version::getVersionString() << "\n";
            return 0;
        }
        if (arg == "--help" || arg == "-h") {
            std::cout << "mtype-language-server " << mType::version::getVersionString() << "\n\n";
            std::cout << "Usage:\n";
            std::cout << "  " << argv[0] << "              - Run language server over stdio\n";
            std::cout << "  " << argv[0] << " --version   - Print version\n";
            std::cout << "  " << argv[0] << " --help      - Show this help\n";
            return 0;
        }
    }

    // Set stdin/stdout to binary mode on Windows to avoid CR/LF issues
    #ifdef _WIN32
    _setmode(_fileno(stdin), _O_BINARY);
    _setmode(_fileno(stdout), _O_BINARY);
    #endif
    // Input is read on another thread, which must not flush cout.
    std::cin.tie(nullptr);

    try {
        mtype::lsp::MTypeLanguageServer server(std::cin, std::cout);
        return server.run();
    } catch (const std::exception& e) {
        fail(e.what());
    } catch (...) {
        fail("unknown exception");
    }
}
