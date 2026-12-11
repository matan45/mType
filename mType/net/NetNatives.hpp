#pragma once
#include <span>
#include <cstddef>
#include <cstdint>
#include "../value/ValueType.hpp"
#include "../environment/Environment.hpp"
#include "../environment/registry/NativeRegistry.hpp"
#include <memory>
#include <string>
#include <vector>

namespace vm::runtime { class VirtualMachine; }
namespace runtime { class EventLoop; }

namespace net
{
    class NetNatives
    {
    public:
        // Register all __net_* functions in the environment.
        static void registerAll(std::shared_ptr<environment::Environment> env);

        // Teardown of the interpreter whose Environment is `owner`: closes
        // the sockets and servers it opened and joins their threads.
        // MYT-613: this used to close every socket and server of the process,
        // so destroying one interpreter cut the connections of the others.
        static void cleanup(const void* owner);

    private:
        using NativeContext = environment::NativeContext;

        // ---- HTTP -------------------------------------------------------
        static value::Value __net_http_sendAsync(void* userData, NativeContext& ctx, std::span<const value::Value> args);

        // ---- DNS --------------------------------------------------------
        static value::Value __net_dns_resolveAsync(void* userData, NativeContext& ctx, std::span<const value::Value> args);

        // ---- TCP socket -------------------------------------------------
        static value::Value __net_socket_create(void* userData, NativeContext& ctx, std::span<const value::Value> args);
        static value::Value __net_socket_connectAsync(void* userData, NativeContext& ctx, std::span<const value::Value> args);
        static value::Value __net_socket_sendAsync(void* userData, NativeContext& ctx, std::span<const value::Value> args);
        static value::Value __net_socket_receiveAsync(void* userData, NativeContext& ctx, std::span<const value::Value> args);
        static value::Value __net_socket_close(void* userData, NativeContext& ctx, std::span<const value::Value> args);
        static value::Value __net_socket_isConnected(void* userData, NativeContext& ctx, std::span<const value::Value> args);
        static value::Value __net_socket_setTimeout(void* userData, NativeContext& ctx, std::span<const value::Value> args);

        // ---- TCP server (NetNatives_Server.cpp) --------------------------
        static value::Value __net_tcpserver_create(void* userData, NativeContext& ctx, std::span<const value::Value> args);
        static value::Value __net_tcpserver_listen(void* userData, NativeContext& ctx, std::span<const value::Value> args);
        // MYT-644: listen on one address; the port actually bound.
        static value::Value __net_tcpserver_listenOn(void* userData, NativeContext& ctx, std::span<const value::Value> args);
        static value::Value __net_tcpserver_port(void* userData, NativeContext& ctx, std::span<const value::Value> args);
        static value::Value __net_tcpserver_onConnection(void* userData, NativeContext& ctx, std::span<const value::Value> args);
        static value::Value __net_tcpserver_onError(void* userData, NativeContext& ctx, std::span<const value::Value> args);
        static value::Value __net_tcpserver_stop(void* userData, NativeContext& ctx, std::span<const value::Value> args);

        // ---- helpers ----------------------------------------------------
        // MYT-640: the VM's event loop (created on first use).
        static ::runtime::EventLoop& loopOf(NativeContext& ctx, const char* funcName);
        // listen and listenOn; a failure throws a catchable ConnectionException.
        static void startServer(NativeContext& ctx, int handle, const std::string& host,
                                int64_t port, const char* funcName);
        static void validateArgCount(std::span<const value::Value> args, size_t expected,
                                     const std::string& funcName);
        static std::string extractString(const value::Value& arg, const std::string& funcName);
        static int64_t extractInt(const value::Value& arg, const std::string& funcName);
    };
}
