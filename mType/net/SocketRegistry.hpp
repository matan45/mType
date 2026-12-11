#pragma once
#include "Socket.hpp"
#include "ISocketServer.hpp"
#include <memory>
#include <unordered_map>
#include <mutex>
#include <atomic>
#include <vector>

namespace net
{
    // Thread-safe registry of socket / server resources keyed by integer handles
    // returned to mType code. Lookups throw on invalid or already-closed handles.
    class SocketRegistry
    {
    public:
        static SocketRegistry& instance();

        // MYT-613: `owner` names the interpreter a handle belongs to (its
        // Environment). The registry is process-wide; an interpreter's
        // teardown closes its own handles only (cleanupOwner).

        // Client sockets ----------------------------------------------------
        int registerSocket(std::shared_ptr<ISocket> socket, const void* owner = nullptr);
        std::shared_ptr<ISocket> getSocket(int handle);  // throws if missing
        void closeSocket(int handle);                    // idempotent

        // Server sockets ----------------------------------------------------
        int registerServer(std::shared_ptr<ISocketServer> server, const void* owner = nullptr);
        std::shared_ptr<ISocketServer> getServer(int handle);
        void closeServer(int handle);

        // Forced cleanup at process teardown: every handle.
        void cleanup();
        // Forced cleanup at an interpreter's teardown: the servers and
        // sockets registered for `owner`. Returns the server handles closed.
        std::vector<int> cleanupOwner(const void* owner);

    private:
        SocketRegistry() = default;

        std::mutex mutex;
        std::unordered_map<int, std::shared_ptr<ISocket>> sockets;
        std::unordered_map<int, std::shared_ptr<ISocketServer>> servers;
        std::unordered_map<int, const void*> socketOwners;
        std::unordered_map<int, const void*> serverOwners;
        std::atomic<int> nextSocketHandle{1};
        std::atomic<int> nextServerHandle{1};
    };
}
