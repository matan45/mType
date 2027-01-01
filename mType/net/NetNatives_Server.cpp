#include "NetNatives.hpp"
#include <cstddef>
#include <cstdint>

#include "NetPlatform.hpp"

#include "SocketRegistry.hpp"
#include "NetErrors.hpp"

#include "../constants/StdlibContract.hpp"
#include "../runtime/EventLoop.hpp"
#include "../value/ObjectInstance.hpp"
#include "../environment/registry/ClassDefinition.hpp"
#include "../value/ObjectInstancePool.hpp"
#include "../value/ValueShim.hpp"
#include "../vm/runtime/VirtualMachine.hpp"
#include "../errors/RuntimeException.hpp"
#include "../errors/UserException.hpp"
#include "../vm/runtime/utils/AsyncRejection.hpp"

#include <exception>
#include <functional>
#include <iostream>
#include <mutex>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

// The TCP server natives (__net_tcpserver_*), moved out of NetNatives.cpp
// when MYT-644 added listenOn and port.
namespace net
{
    namespace
    {
        struct ServerCallbacks
        {
            // Null when not set. Held through the VM's NativeCallbacks, so a
            // library is not unloaded while the server can call its code.
            std::shared_ptr<const value::Value> onConnection;
            std::shared_ptr<const value::Value> onError;
            // The program lives for as long as the server listens.
            std::shared_ptr<const void> keepsLoopAlive;
        };

        std::mutex g_serverCallbackMutex;
        std::unordered_map<int, ServerCallbacks> g_serverCallbacks;

        ServerCallbacks getCallbacks(int handle)
        {
            std::lock_guard<std::mutex> lk(g_serverCallbackMutex);
            auto it = g_serverCallbacks.find(handle);
            if (it == g_serverCallbacks.end()) return {};
            return it->second;
        }

        std::shared_ptr<const value::Value> keepCallback(const environment::NativeContext& ctx, const value::Value& cb)
        {
            return ctx.vm ? ctx.vm->getNativeCallbacks().keep(cb) : std::make_shared<const value::Value>(cb);
        }

        void setOnConnection(int handle, std::shared_ptr<const value::Value> cb)
        {
            std::lock_guard<std::mutex> lk(g_serverCallbackMutex);
            g_serverCallbacks[handle].onConnection = std::move(cb);
        }
        void setOnError(int handle, std::shared_ptr<const value::Value> cb)
        {
            std::lock_guard<std::mutex> lk(g_serverCallbackMutex);
            g_serverCallbacks[handle].onError = std::move(cb);
        }
        void setListening(int handle, std::shared_ptr<const void> keepsLoopAlive)
        {
            std::lock_guard<std::mutex> lk(g_serverCallbackMutex);
            g_serverCallbacks[handle].keepsLoopAlive = std::move(keepsLoopAlive);
        }
        void clearCallbacks(int handle)
        {
            std::lock_guard<std::mutex> lk(g_serverCallbackMutex);
            g_serverCallbacks.erase(handle);
        }

        // What an async callback throws rejects its promise, which nobody
        // awaits here; what another one throws is reported the same way.
        void invokeCallback(vm::runtime::VirtualMachine& vm, const value::Value& callback, const value::Value& arg)
        {
            try
            {
                if (const auto* lambda = value::isLambda(callback) ? &value::asLambda(callback) : nullptr; lambda && *lambda)
                {
                    vm.invokeLambda(*lambda, {arg});
                }
                else if (value::isObject(callback) && value::asObject(callback))
                {
                    vm.invokeMethod(value::asObject(callback), constants::stdlib::asyncConsumer::ACCEPT_CALL,
                                    std::span<const value::Value>(&arg, 1));
                }
            }
            catch (const errors::UserException& thrown)
            {
                vm.watchRejection(vm::runtime::utils::rejectedPromiseFor(thrown));
            }
            catch (const errors::ScriptException& error)
            {
                vm.watchRejection(vm::runtime::utils::rejectedPromiseFor(error, vm.getEnvironment()));
            }
        }

        value::Value makeTcpSocketInstance(environment::Environment& env, int handle)
        {
            auto classDef = env.findClass("TcpSocket");
            if (!classDef)
                throw errors::RuntimeException("TcpSocket class not loaded");
            auto inst = value::ObjectInstancePool::getInstance().acquire(classDef);
            inst->setField("handle", static_cast<int64_t>(handle));
            return inst;
        }

        // Runs on the server's accept thread: registers the client socket and
        // posts the onConnection callback to the VM thread.
        std::function<void(uintptr_t)> acceptHandler(const std::shared_ptr<environment::Environment>& env,
                                                     const std::shared_ptr<vm::runtime::VirtualMachine>& vm,
                                                     ::runtime::EventLoop* loop, int handle)
        {
            return [env, vm, loop, handle](uintptr_t clientFd) {
#ifdef _WIN32
                int clientHandle = SocketRegistry::instance().registerSocket(
                    std::make_shared<SocketImpl>(clientFd), env.get());
#else
                int clientHandle = SocketRegistry::instance().registerSocket(
                    std::make_shared<SocketImpl>(static_cast<int>(clientFd)), env.get());
#endif
                loop->post([env, vm, handle, clientHandle]() {
                    auto cbs = getCallbacks(handle);
                    if (cbs.onConnection && vm)
                        invokeCallback(*vm, *cbs.onConnection,
                                       makeTcpSocketInstance(*env, clientHandle));
                });
            };
        }

        // Runs on the accept thread: posts the onError callback, with a
        // Network*Exception (NetErrors.hpp) when the script loaded one.
        std::function<void(const std::string&)> errorHandler(
            const std::shared_ptr<environment::Environment>& env,
            const std::shared_ptr<vm::runtime::VirtualMachine>& vm,
            ::runtime::EventLoop* loop, int handle)
        {
            return [vm, loop, handle, env](const std::string& errMsg) {
                loop->post([vm, handle, errMsg, env]() {
                    auto cbs = getCallbacks(handle);
                    if (cbs.onError && vm)
                    {
                        auto error = makeNetError(env, errMsg);
                        invokeCallback(*vm, *cbs.onError,
                                       error ? error->instance : value::Value(errMsg));
                    }
                });
            };
        }
    }

    void NetNatives::cleanup(const void* owner)
    {
        const std::vector<int> closedServers = SocketRegistry::instance().cleanupOwner(owner);
        std::lock_guard<std::mutex> lk(g_serverCallbackMutex);
        for (int handle : closedServers)
        {
            g_serverCallbacks.erase(handle);
        }
    }

    value::Value NetNatives::__net_tcpserver_create(void* userData, environment::NativeContext& ctx,
                                                    std::span<const value::Value> args)
    {
        validateArgCount(args, 0, "__net_tcpserver_create");
        auto srv = std::make_shared<SocketServerImpl>();
        return static_cast<int64_t>(SocketRegistry::instance().registerServer(srv, ctx.env.get()));
    }

    value::Value NetNatives::__net_tcpserver_listen(void* userData, environment::NativeContext& ctx,
                                                    std::span<const value::Value> args)
    {
        validateArgCount(args, 2, "__net_tcpserver_listen");
        int     handle = static_cast<int>(extractInt(args[0], "__net_tcpserver_listen"));
        int64_t port   = extractInt(args[1], "__net_tcpserver_listen");
        startServer(ctx, handle, "", port, "__net_tcpserver_listen");
        return std::monostate{};
    }

    // MYT-644: listens on one IPv4 address (e.g. "127.0.0.1") instead of
    // every interface.
    value::Value NetNatives::__net_tcpserver_listenOn(void* userData, environment::NativeContext& ctx,
                                                      std::span<const value::Value> args)
    {
        validateArgCount(args, 3, "__net_tcpserver_listenOn");
        int         handle = static_cast<int>(extractInt(args[0], "__net_tcpserver_listenOn"));
        std::string host   = extractString(args[1], "__net_tcpserver_listenOn");
        int64_t     port   = extractInt(args[2], "__net_tcpserver_listenOn");
        startServer(ctx, handle, host, port, "__net_tcpserver_listenOn");
        return std::monostate{};
    }

    // MYT-644: the port a server listens on: the one the system picked when
    // it was asked for port 0.
    value::Value NetNatives::__net_tcpserver_port(void* userData, environment::NativeContext& ctx,
                                                  std::span<const value::Value> args)
    {
        validateArgCount(args, 1, "__net_tcpserver_port");
        int handle = static_cast<int>(extractInt(args[0], "__net_tcpserver_port"));
        return static_cast<int64_t>(SocketRegistry::instance().getServer(handle)->boundPort());
    }

    void NetNatives::startServer(environment::NativeContext& ctx, int handle, const std::string& host,
                                 int64_t port, const char* funcName)
    {
        auto env = ctx.env;
        auto vm  = ctx.vm;
        // The server's callbacks keep `vm` alive, and with it the loop.
        ::runtime::EventLoop* loop = &loopOf(ctx, funcName);

        // MYT-644: a closed handle, a port in use or a bad address is a
        // ConnectionException the script can catch. Thrown after the catch
        // block (MYT-642: never from inside one).
        std::optional<std::string> failure;
        try
        {
            SocketRegistry::instance().getServer(handle)->start(
                static_cast<int>(port), host,
                acceptHandler(env, vm, loop, handle),
                errorHandler(env, vm, loop, handle));
        }
        catch (const std::exception& e)
        {
            failure = e.what();
        }
        if (failure)
        {
            throwNetError(env, *failure);
        }
        setListening(handle, loop->keepAlive());
    }

    value::Value NetNatives::__net_tcpserver_onConnection(void* userData,
                                                          environment::NativeContext& ctx,
                                                          std::span<const value::Value> args)
    {
        validateArgCount(args, 2, "__net_tcpserver_onConnection");
        setOnConnection(static_cast<int>(extractInt(args[0], "__net_tcpserver_onConnection")),
                        keepCallback(ctx, args[1]));
        return std::monostate{};
    }

    value::Value NetNatives::__net_tcpserver_onError(void* userData, environment::NativeContext& ctx,
                                                     std::span<const value::Value> args)
    {
        validateArgCount(args, 2, "__net_tcpserver_onError");
        setOnError(static_cast<int>(extractInt(args[0], "__net_tcpserver_onError")),
                   keepCallback(ctx, args[1]));
        return std::monostate{};
    }

    value::Value NetNatives::__net_tcpserver_stop(void* userData, environment::NativeContext& ctx,
                                                  std::span<const value::Value> args)
    {
        validateArgCount(args, 1, "__net_tcpserver_stop");
        int handle = static_cast<int>(extractInt(args[0], "__net_tcpserver_stop"));
        clearCallbacks(handle);
        SocketRegistry::instance().closeServer(handle);
        return std::monostate{};
    }
}
