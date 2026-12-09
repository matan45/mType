#pragma once
#include <functional>
#include <cstdint>
#include <string>

namespace net
{
    // Abstract server socket interface so Win and POSIX implementations
    // can be stored uniformly in SocketRegistry.
    class ISocketServer
    {
    public:
        virtual ~ISocketServer() = default;

        // Bind + listen on `port` (0: a port the system picks) of `host`, an
        // IPv4 address ("" listens on every interface). Throws
        // std::runtime_error("connection:...") when it cannot.
        virtual void start(int port,
                           const std::string& host,
                           std::function<void(uintptr_t)> onAccept,
                           std::function<void(const std::string&)> onError) = 0;

        virtual void stop() = 0;

        // MYT-644: the port start() bound (the one the system picked for
        // port 0); 0 before start().
        virtual int boundPort() const = 0;
    };
}
