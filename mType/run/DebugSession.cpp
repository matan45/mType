#include "DebugSession.hpp"
#include "ErrorReporting.hpp"
#include "StdinInput.hpp"
#include "../debugger/DebugContext.hpp"
#include "../debugger/DebuggerConstants.hpp"
#include "../debugger/DebugHookHelper.hpp"
#include "../debugger/DebugProtocol.hpp"
#include "../gc/GC.hpp"
#include "../runtime/EventLoop.hpp"
#include "../vm/runtime/VirtualMachine.hpp"
#include "../services/ScriptInterpreter.hpp"
#include "../environment/EnvironmentBuilder.hpp"
#include "../reflection/ReflectionNatives.hpp"
#include "../json/JsonNatives.hpp"
// Socket transport for --debug-port attach. Pick the platform implementation;
// the Win/Posix .cpp files are mutually excluded by the build (see premake), so
// referencing the wrong one would fail to link (mac/Linux CI).
#ifdef _WIN32
#   include "../net/WinSocket.hpp"
    using DebugSocket       = net::WinSocket;
    using DebugSocketServer = net::WinSocketServer;
#else
#   include "../net/PosixSocket.hpp"
    using DebugSocket       = net::PosixSocket;
    using DebugSocketServer = net::PosixSocketServer;
#endif

#include <atomic>
#include <cstdint>
#include <functional>
#include <future>
#include <iostream>
#include <memory>
#include <string>
#include <thread>
#include <utility>

using namespace services;
using namespace environment;

// RAII guard to restore std::cout and clear the protocol stream on any exit path
struct StdoutGuard {
    std::streambuf* original;
    StdoutGuard(std::streambuf* buf) : original(buf) {}
    ~StdoutGuard() {
        debugger::DebugProtocol::setProtocolStream(nullptr);
        std::cout.rdbuf(original);
    }
};

namespace
{
    // Makes lines of what a client sends.
    class LineReader
    {
    public:
        // `receive` waits for the next piece; an empty one is the end.
        explicit LineReader(std::function<std::string()> receive)
            : receive(std::move(receive))
        {
        }

        bool operator()(std::string& line)
        {
            std::string::size_type end;
            while ((end = buffer.find('\n')) == std::string::npos)
            {
                const std::string piece = receive();
                if (piece.empty())
                {
                    line = std::exchange(buffer, {});
                    return !line.empty();
                }
                buffer += piece;
            }
            line = buffer.substr(0, end);
            if (!line.empty() && line.back() == '\r') { line.pop_back(); }
            buffer.erase(0, end + 1);
            return true;
        }

    private:
        std::function<std::string()> receive;
        std::string buffer;
    };

    // Stops at the entry, so that the debugger can set its breakpoints, until
    // it lets the script go on.
    void waitAtEntry(const std::string& filename)
    {
        debugger::DebugHookHelper::notifyScriptStart(filename);

        // The frame to show while there is no script code running yet.
        const errors::SourceLocation entry(filename, 1, 1);
        debugger::DebugHookHelper::enterFunctionHook(debugger::constants::SCRIPT_FRAME, entry);

        auto& debugCtx = debugger::DebugContext::getInstance();
        debugCtx.pause();
        debugger::DebugProtocol::sendStoppedEvent("entry", entry);
        debugCtx.waitForResume();
    }

    // Runs the script as without the debugger: with the paths and packages of
    // its project, and the same report of an error. Gives the exit code.
    int runDebuggedScript(ScriptInterpreter& interpreter, const std::string& filename)
    {
        bool failed = false;
        try
        {
            interpreter.tryLoadAmbientProject(filename);
            interpreter.runScript(filename);
        }
        catch (const std::exception& e)
        {
            runMain::reportException(e);
            failed = true;
        }
        debugger::DebugHookHelper::exitFunctionHook(debugger::constants::SCRIPT_FRAME);
        debugger::DebugHookHelper::notifyScriptComplete(filename, failed);
        return failed ? 1 : 0;
    }

    // Debugs the script for the client that `receive` hears. `endReader`
    // ends the thread that waits there. Gives the exit code of the program.
    int runDebugSession(const std::string& filename, ScriptInterpreter& interpreter,
                        const std::function<std::string()>& receive,
                        const std::function<void(std::thread&)>& endReader)
    {
        debugger::DebugServer debugServer;
        debugServer.setEnvironment(interpreter.getEnvironment());

        std::thread reader([&]()
        {
            debugServer.run(LineReader(receive));
            // A client that has gone cannot let the script go on.
            debugger::DebugContext::getInstance().stop();
        });

        waitAtEntry(filename);
        // In bytecode mode, the VM has the variables.
        if (auto vm = interpreter.getVM()) { debugServer.setVM(vm); }
        const int exitCode = runDebuggedScript(interpreter, filename);

        endReader(reader);
        return exitCode;
    }
}

int runInDebugMode(const std::string& filename,
                   constants::ExecutionMode execMode)
{
    // Redirect std::cout to stderr so that print() output doesn't corrupt
    // the debug protocol on stdout. Protocol messages use a dedicated stream
    // backed by the original stdout.
    auto* originalStdoutBuf = std::cout.rdbuf();
    std::cout.rdbuf(std::cerr.rdbuf());
    std::ostream protocolStream(originalStdoutBuf);
    debugger::DebugProtocol::setProtocolStream(&protocolStream);
    StdoutGuard stdoutGuard(originalStdoutBuf);

    int exitCode = 1;
    try
    {
        debugger::DebugContext::initialize();

        ScriptInterpreter interpreter(execMode);
        interpreter.enableDebugging();

        // Whoever closes stdin has started this process and is gone: a server
        // would listen for ever. A client that attached may leave.
        auto* loop = interpreter.getVM()->ensureEventLoop();
        StdinInput input;
        exitCode = runDebugSession(filename, interpreter,
            [&input, loop]()
            {
                auto text = input.receive();
                if (text.empty()) loop->stop();
                return text;
            },
            [&input](std::thread& reader) { input.endReader(reader); });
    }
    catch (const std::exception& e)
    {
        std::cerr << "Debug session error: " << e.what() << std::endl;
    }
    debugger::DebugContext::shutdown();
    return exitCode;
    // StdoutGuard restores std::cout and clears protocol stream on all exit paths
}

namespace
{
    // Listens for a single attaching debug client, and blocks until it connects
    // (the engine/host equivalent of stdin).
    std::shared_ptr<net::ISocket> waitForClient(DebugSocketServer& server, int port)
    {
        // Shared with the accept thread, which outlives this function.
        const auto client = std::make_shared<std::promise<uintptr_t>>();
        const auto accepted = std::make_shared<std::atomic<bool>>(false);

        server.start(port, /*host: every interface*/ "",
            [client, accepted](uintptr_t fd)
            {
                // Additional connections are ignored: one debug client at a time.
                if (!accepted->exchange(true)) { client->set_value(fd); }
            },
            [](const std::string& err)
            {
                std::cerr << "Debug socket error: " << err << std::endl;
            });

        std::cerr << "mType debug server listening on port " << port
                  << " - waiting for a debugger to attach..." << std::endl;

        const uintptr_t clientFd = client->get_future().get();
#ifdef _WIN32
        return std::make_shared<DebugSocket>(clientFd);
#else
        return std::make_shared<DebugSocket>(static_cast<int>(clientFd));
#endif
    }
}

int runInDebugModePort(const std::string& filename,
                       constants::ExecutionMode execMode,
                       int port)
{
    int exitCode = 1;
    try
    {
        // Initialize debug context
        debugger::DebugContext::initialize();

        // Create interpreter and enable debugging
        ScriptInterpreter interpreter(execMode);
        interpreter.enableDebugging();

        DebugSocketServer server;
        const std::shared_ptr<net::ISocket> sock = waitForClient(server, port);

        // Route protocol output to the socket; read commands back from it.
        debugger::DebugProtocol::setProtocolWriter(
            [sock](const std::string& line)
            {
                try { sock->send(line + "\n"); }
                catch (...) { /* client gone; the read side will detect EOF */ }
            });

        // Closing the socket ends the wait of the reader's recv().
        exitCode = runDebugSession(filename, interpreter,
            [sock]()
            {
                try { return sock->recv(4096); }
                catch (...) { return std::string(); }
            },
            [sock, &server](std::thread& reader)
            {
                server.stop();
                sock->close();
                reader.join();
            });
    }
    catch (const std::exception& e)
    {
        std::cerr << "Debug session error: " << e.what() << std::endl;
    }
    debugger::DebugProtocol::setProtocolWriter(nullptr);
    debugger::DebugContext::shutdown();
    return exitCode;
}
