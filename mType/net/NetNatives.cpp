#include "NetNatives.hpp"
#include <cstddef>
#include <cstdint>

#include "NetPlatform.hpp"

#include "SocketRegistry.hpp"
#include "AsyncHelper.hpp"
#include "NetErrors.hpp"
#include "HashMapMarshal.hpp"

#include "../runtime/EventLoop.hpp"
#include "../value/ObjectInstance.hpp"
#include "../environment/registry/ClassDefinition.hpp"
#include "../value/AsyncPromiseValue.hpp"
#include "../value/NativeArray.hpp"
#include "../value/ObjectInstancePool.hpp"
#include "../value/ValueShim.hpp"
#include "../vm/runtime/VirtualMachine.hpp"
#include "../vm/runtime/context/ExecutionContext.hpp"
#include "../errors/RuntimeException.hpp"

#include <iostream>
#include <mutex>
#include <unordered_map>
#include <vector>

namespace net
{
    // MYT-640: the VM's event loop (created on first use). Every async
    // native settles its promise through it, on the VM thread; without a
    // loop the promise used to be settled on the worker thread.
    ::runtime::EventLoop& NetNatives::loopOf(environment::NativeContext& ctx, const char* funcName)
    {
        if (!ctx.vm)
        {
            throw errors::RuntimeException(std::string(funcName) + ": VM context is not available");
        }
        return *ctx.vm->ensureEventLoop();
    }

    void NetNatives::registerAll(std::shared_ptr<environment::Environment> env)
    {
#ifdef _WIN32
        WinSockInit::ensure();
#endif
        auto reg = env->getNativeRegistry();

        reg->registerNativeFunction("__net_http_sendAsync",        { nullptr, __net_http_sendAsync });
        reg->registerNativeFunction("__net_dns_resolveAsync",      { nullptr, __net_dns_resolveAsync });
        reg->registerNativeFunction("__net_socket_create",         { nullptr, __net_socket_create });
        reg->registerNativeFunction("__net_socket_connectAsync",   { nullptr, __net_socket_connectAsync });
        reg->registerNativeFunction("__net_socket_sendAsync",      { nullptr, __net_socket_sendAsync });
        reg->registerNativeFunction("__net_socket_receiveAsync",   { nullptr, __net_socket_receiveAsync });
        reg->registerNativeFunction("__net_socket_close",          { nullptr, __net_socket_close });
        reg->registerNativeFunction("__net_socket_isConnected",    { nullptr, __net_socket_isConnected });
        reg->registerNativeFunction("__net_socket_setTimeout",     { nullptr, __net_socket_setTimeout });
        reg->registerNativeFunction("__net_tcpserver_create",      { nullptr, __net_tcpserver_create });
        reg->registerNativeFunction("__net_tcpserver_listen",      { nullptr, __net_tcpserver_listen });
        reg->registerNativeFunction("__net_tcpserver_listenOn",    { nullptr, __net_tcpserver_listenOn });  // MYT-644
        reg->registerNativeFunction("__net_tcpserver_port",        { nullptr, __net_tcpserver_port });      // MYT-644
        reg->registerNativeFunction("__net_tcpserver_onConnection",{ nullptr, __net_tcpserver_onConnection });
        reg->registerNativeFunction("__net_tcpserver_onError",     { nullptr, __net_tcpserver_onError });
        reg->registerNativeFunction("__net_tcpserver_stop",        { nullptr, __net_tcpserver_stop });
    }

    void NetNatives::validateArgCount(std::span<const value::Value> args, size_t expected,
                                      const std::string& funcName)
    {
        if (args.size() != expected)
        {
            throw errors::RuntimeException(funcName + " expects " + std::to_string(expected) +
                                           " args, got " + std::to_string(args.size()));
        }
    }

    std::string NetNatives::extractString(const value::Value& arg, const std::string& funcName)
    {
        // MYT-317: SSO-aware. Folds all three string forms into one branch.
        if (value::isAnyString(arg)) return std::string(value::asStringView(arg));
        throw errors::RuntimeException(funcName + ": expected string argument");
    }

    int64_t NetNatives::extractInt(const value::Value& arg, const std::string& funcName)
    {
        if (value::isInt(arg)) return value::asInt(arg);
        throw errors::RuntimeException(funcName + ": expected int argument");
    }

    value::Value NetNatives::__net_http_sendAsync(void* userData, environment::NativeContext& ctx,
                                                  std::span<const value::Value> args)
    {
        validateArgCount(args, 5, "__net_http_sendAsync");
        std::string method    = extractString(args[0], "__net_http_sendAsync");
        std::string url       = extractString(args[1], "__net_http_sendAsync");
        std::string body      = extractString(args[2], "__net_http_sendAsync");
        auto        headers   = hashMapToStdMap(args[3]);
        int64_t     timeoutMs = extractInt(args[4], "__net_http_sendAsync");

        auto env = ctx.env;
        ::runtime::EventLoop& loop = loopOf(ctx, "__net_http_sendAsync");

        HttpRequestData req;
        req.method    = method;
        req.url       = url;
        req.body      = body;
        req.headers   = std::move(headers);
        req.timeoutMs = static_cast<int>(timeoutMs);

        auto promise = runAsync<HttpResponseData>(
            loop,
            [req]() {
                HttpClientImpl client;
                return client.send(req);
            },
            // On the VM thread (MYT-640): looks up classes and takes
            // instances from the pool.
            [env](HttpResponseData resp) -> value::Value {
                auto classDef = env->findClass("HttpResponse");
                if (!classDef)
                    throw errors::RuntimeException("HttpResponse class not loaded");
                auto inst = value::ObjectInstancePool::getInstance().acquire(classDef);
                inst->setField("status", static_cast<int64_t>(resp.status));
                inst->setField("body",   resp.body);
                inst->setField("headers", stdMapToHashMap(env, resp.headers));
                return inst;
            },
            env);  // MYT-644: a failure rejects with a Network*Exception

        return value::Value(std::static_pointer_cast<value::PromiseValue>(promise));
    }

    value::Value NetNatives::__net_dns_resolveAsync(void* userData, environment::NativeContext& ctx,
                                                    std::span<const value::Value> args)
    {
        validateArgCount(args, 1, "__net_dns_resolveAsync");
        std::string host = extractString(args[0], "__net_dns_resolveAsync");

        ::runtime::EventLoop& loop = loopOf(ctx, "__net_dns_resolveAsync");

        auto promise = runAsync<std::vector<std::string>>(
            loop,
            [host]() -> std::vector<std::string> {
#ifdef _WIN32
                WinSockInit::ensure();
#endif
                addrinfo hints{};
                hints.ai_family   = AF_UNSPEC;
                hints.ai_socktype = SOCK_STREAM;
                addrinfo* res = nullptr;
                int rc = getaddrinfo(host.c_str(), nullptr, &hints, &res);
                if (rc != 0 || !res)
                    throw std::runtime_error("dns:could not resolve host '" + host + "'");
                std::vector<std::string> out;
                for (addrinfo* ai = res; ai; ai = ai->ai_next)
                {
                    char buf[INET6_ADDRSTRLEN] = {0};
                    if (ai->ai_family == AF_INET)
                    {
                        inet_ntop(AF_INET,
                                  &reinterpret_cast<sockaddr_in*>(ai->ai_addr)->sin_addr,
                                  buf, sizeof(buf));
                        out.emplace_back(buf);
                    }
                    else if (ai->ai_family == AF_INET6)
                    {
                        inet_ntop(AF_INET6,
                                  &reinterpret_cast<sockaddr_in6*>(ai->ai_addr)->sin6_addr,
                                  buf, sizeof(buf));
                        out.emplace_back(buf);
                    }
                }
                freeaddrinfo(res);
                return out;
            },
            [](std::vector<std::string> addrs) -> value::Value {
                auto arr = std::make_shared<value::NativeArray>(addrs.size(), value::ValueType::STRING);
                for (size_t i = 0; i < addrs.size(); ++i) arr->set(i, addrs[i]);
                return arr;
            },
            ctx.env);  // MYT-644

        return value::Value(std::static_pointer_cast<value::PromiseValue>(promise));
    }

    value::Value NetNatives::__net_socket_create(void* userData, environment::NativeContext& ctx,
                                                 std::span<const value::Value> args)
    {
        validateArgCount(args, 0, "__net_socket_create");
        auto sock = std::make_shared<SocketImpl>();
        return static_cast<int64_t>(SocketRegistry::instance().registerSocket(sock, ctx.env.get()));
    }

    value::Value NetNatives::__net_socket_connectAsync(void* userData, environment::NativeContext& ctx,
                                                       std::span<const value::Value> args)
    {
        validateArgCount(args, 3, "__net_socket_connectAsync");
        int         handle = static_cast<int>(extractInt(args[0], "__net_socket_connectAsync"));
        std::string host   = extractString(args[1], "__net_socket_connectAsync");
        int64_t     port   = extractInt(args[2], "__net_socket_connectAsync");
        ::runtime::EventLoop& loop = loopOf(ctx, "__net_socket_connectAsync");
        auto promise = runAsyncVoid(loop, [handle, host, port]() {
            SocketRegistry::instance().getSocket(handle)->connect(host, static_cast<int>(port));
        }, ctx.env);  // MYT-644
        return value::Value(std::static_pointer_cast<value::PromiseValue>(promise));
    }

    value::Value NetNatives::__net_socket_sendAsync(void* userData, environment::NativeContext& ctx,
                                                    std::span<const value::Value> args)
    {
        validateArgCount(args, 2, "__net_socket_sendAsync");
        int         handle = static_cast<int>(extractInt(args[0], "__net_socket_sendAsync"));
        std::string data   = extractString(args[1], "__net_socket_sendAsync");
        ::runtime::EventLoop& loop = loopOf(ctx, "__net_socket_sendAsync");
        auto promise = runAsync<int>(loop, [handle, data]() {
            return SocketRegistry::instance().getSocket(handle)->send(data);
        }, [](int sent) -> value::Value { return static_cast<int64_t>(sent); }, ctx.env);  // MYT-644
        return value::Value(std::static_pointer_cast<value::PromiseValue>(promise));
    }

    value::Value NetNatives::__net_socket_receiveAsync(void* userData, environment::NativeContext& ctx,
                                                       std::span<const value::Value> args)
    {
        validateArgCount(args, 2, "__net_socket_receiveAsync");
        int     handle   = static_cast<int>(extractInt(args[0], "__net_socket_receiveAsync"));
        int64_t maxBytes = extractInt(args[1], "__net_socket_receiveAsync");
        ::runtime::EventLoop& loop = loopOf(ctx, "__net_socket_receiveAsync");
        auto promise = runAsync<std::string>(loop, [handle, maxBytes]() {
            return SocketRegistry::instance().getSocket(handle)->recv(static_cast<int>(maxBytes));
        }, [](std::string s) -> value::Value { return s; }, ctx.env);  // MYT-644
        return value::Value(std::static_pointer_cast<value::PromiseValue>(promise));
    }

    value::Value NetNatives::__net_socket_close(void* userData, environment::NativeContext& ctx,
                                                std::span<const value::Value> args)
    {
        validateArgCount(args, 1, "__net_socket_close");
        SocketRegistry::instance().closeSocket(
            static_cast<int>(extractInt(args[0], "__net_socket_close")));
        return std::monostate{};
    }

    value::Value NetNatives::__net_socket_isConnected(void* userData, environment::NativeContext& ctx,
                                                      std::span<const value::Value> args)
    {
        validateArgCount(args, 1, "__net_socket_isConnected");
        try {
            return SocketRegistry::instance()
                .getSocket(static_cast<int>(extractInt(args[0], "__net_socket_isConnected")))
                ->isConnected();
        }
        catch (...) { return false; }
    }

    value::Value NetNatives::__net_socket_setTimeout(void* userData, environment::NativeContext& ctx,
                                                     std::span<const value::Value> args)
    {
        validateArgCount(args, 2, "__net_socket_setTimeout");
        SocketRegistry::instance()
            .getSocket(static_cast<int>(extractInt(args[0], "__net_socket_setTimeout")))
            ->setTimeout(static_cast<int>(extractInt(args[1], "__net_socket_setTimeout")));
        return std::monostate{};
    }
}
