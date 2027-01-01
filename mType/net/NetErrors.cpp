#include "NetErrors.hpp"
#include <cstddef>
#include <cstdint>
#include <exception>
#include <iostream>
#include <utility>
#include "../value/PromiseValue.hpp"
#include "../value/ObjectInstance.hpp"
#include "../environment/registry/ClassDefinition.hpp"
#include "../value/ObjectInstancePool.hpp"
#include "../errors/UserException.hpp"
#include "../errors/RuntimeException.hpp"
#include "../vm/runtime/utils/ErrorLocationHelper.hpp"

namespace net
{
    namespace
    {
        // Split "kind:rest of message" — returns ("kind", "rest") or ("", message).
        std::pair<std::string, std::string> splitKind(const std::string& msg)
        {
            size_t colon = msg.find(':');
            if (colon == std::string::npos) return {"", msg};
            std::string kind = msg.substr(0, colon);
            std::string rest = msg.substr(colon + 1);
            if (kind == "dns" || kind == "timeout" || kind == "connection" || kind == "http")
            {
                return {kind, rest};
            }
            return {"", msg};
        }

        std::string kindToClassName(const std::string& kind)
        {
            if (kind == "dns") return "DnsException";
            if (kind == "timeout") return "TimeoutException";
            if (kind == "connection") return "ConnectionException";
            if (kind == "http") return "HttpException";
            return "NetworkException";
        }

        // The class for `className`, or NetworkException when the script has
        // not loaded it.
        std::shared_ptr<runtimeTypes::klass::ClassDefinition> findNetClass(
            const environment::Environment& env, const std::string& className)
        {
            if (auto classDef = env.findClass(className)) return classDef;
            if (className != "NetworkException") return env.findClass("NetworkException");
            return nullptr;
        }

        // An instance of a Network*Exception class. The constructor does not
        // run, so every field the class declares is set here.
        value::Value newNetException(const std::shared_ptr<runtimeTypes::klass::ClassDefinition>& classDef,
                                     const std::string& message)
        {
            auto instance = value::ObjectInstancePool::getInstance().acquire(classDef);
            instance->setField("message", message);
            instance->setField("stackTrace", std::string{});
            if (classDef->getName() == "HttpException")
            {
                instance->setField("status", static_cast<int64_t>(0));
            }
            return value::Value(instance);
        }
    }

    std::optional<NetError> makeNetError(const std::shared_ptr<environment::Environment>& env,
                                         const std::string& raw)
    {
        if (!env)
        {
            return std::nullopt;
        }
        auto [kind, rest] = splitKind(raw);
        if (auto classDef = findNetClass(*env, kindToClassName(kind)))
        {
            return NetError{newNetException(classDef, rest), classDef->getName()};
        }
        auto fallback = vm::runtime::utils::ErrorLocationHelper::makeUserExceptionInstance(
            env, "RuntimeException", rest);
        if (!fallback)
        {
            return std::nullopt;
        }
        return NetError{fallback->value, fallback->className};
    }

    void rejectWithNetError(value::PromiseValue& promise,
                            const std::shared_ptr<environment::Environment>& env,
                            const std::string& raw) noexcept
    {
        // Building the instance must not keep the promise from settling: an
        // awaiting task would wait forever.
        std::optional<NetError> error;
        try
        {
            error = makeNetError(env, raw);
        }
        catch (const std::exception& e)
        {
            std::cerr << "[net] could not build the exception for '" << raw << "': " << e.what() << std::endl;
        }
        catch (...)
        {
            std::cerr << "[net] could not build the exception for '" << raw << "'" << std::endl;
        }

        try
        {
            if (error)
            {
                value::PromiseRejection reason;
                reason.exceptionValue = error->instance;
                reason.exceptionTypeName = error->className;
                reason.message = raw;
                promise.reject(std::move(reason));
            }
            else
            {
                promise.reject(raw);
            }
        }
        catch (const std::exception& e)
        {
            std::cerr << "[net] promise reject failed: " << e.what() << std::endl;
        }
        catch (...)
        {
            std::cerr << "[net] promise reject failed: unknown error" << std::endl;
        }
    }

    [[noreturn]] void throwNetError(const std::shared_ptr<environment::Environment>& env,
                                    const std::string& raw)
    {
        auto error = makeNetError(env, raw);
        if (!error)
        {
            throw errors::RuntimeException(raw);
        }
        throw errors::UserException(error->instance, error->className);
    }
}
