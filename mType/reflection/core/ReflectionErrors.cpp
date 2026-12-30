#include "ReflectionErrors.hpp"
#include <array>
#include <cstddef>
#include "DefaultedInstance.hpp"
#include "../../environment/Environment.hpp"
#include "../../environment/registry/ClassDefinition.hpp"
#include "../../errors/RuntimeException.hpp"
#include "../../errors/UserException.hpp"
#include "../../value/ObjectInstance.hpp"

namespace reflection
{
    namespace
    {
        constexpr const char* REFLECTIVE_BASE = "ReflectiveOperationException";
        constexpr const char* RUNTIME_EXCEPTION = "RuntimeException";
        constexpr const char* EXCEPTION = "Exception";

        bool isReflective(ReflectionErrors::Kind kind)
        {
            return kind != ReflectionErrors::Kind::IllegalArgument &&
                   kind != ReflectionErrors::Kind::UnsupportedOperation &&
                   kind != ReflectionErrors::Kind::IndexOutOfBounds &&
                   kind != ReflectionErrors::Kind::IllegalState;
        }

        // The classes to try, most specific first; unused entries are null.
        std::array<const char*, 4> fallbackChain(ReflectionErrors::Kind kind)
        {
            if (isReflective(kind))
            {
                return {ReflectionErrors::className(kind), REFLECTIVE_BASE, RUNTIME_EXCEPTION, EXCEPTION};
            }
            return {ReflectionErrors::className(kind), RUNTIME_EXCEPTION, EXCEPTION, nullptr};
        }

        std::string prefixedMessage(ReflectionErrors::Kind kind, const std::string& message)
        {
            return std::string(ReflectionErrors::className(kind)) + ": " + message;
        }

        value::Value newException(const std::shared_ptr<runtimeTypes::klass::ClassDefinition>& classDef,
                                  const std::string& message)
        {
            auto instance = DefaultedInstance::create(classDef);
            instance->setField("message", message);
            instance->setField("stackTrace", std::string());
            return value::Value(instance);
        }
    }

    const char* ReflectionErrors::className(Kind kind)
    {
        switch (kind)
        {
            case Kind::ClassNotFound: return "ClassNotFoundException";
            case Kind::NoSuchField: return "NoSuchFieldException";
            case Kind::NoSuchMethod: return "NoSuchMethodException";
            case Kind::IllegalAccess: return "IllegalAccessException";
            case Kind::Instantiation: return "InstantiationException";
            case Kind::IllegalArgument: return "IllegalArgumentException";
            case Kind::UnsupportedOperation: return "UnsupportedOperationException";
            case Kind::IndexOutOfBounds: return "IndexOutOfBoundsException";
            case Kind::IllegalState: return "IllegalStateException";
        }
        return REFLECTIVE_BASE;
    }

    void ReflectionErrors::raise(const std::shared_ptr<environment::Environment>& env,
                                 Kind kind, const std::string& message)
    {
        if (env) raise(*env, kind, message);
        throw errors::RuntimeException(prefixedMessage(kind, message));
    }

    void ReflectionErrors::raise(const environment::Environment& env, Kind kind, const std::string& message)
    {
        const auto chain = fallbackChain(kind);
        for (size_t level = 0; level < chain.size() && chain[level]; ++level)
        {
            auto classDef = env.findClass(chain[level]);
            if (!classDef) continue;
            const std::string text = level == 0 ? message : prefixedMessage(kind, message);
            throw errors::UserException(newException(classDef, text), classDef->getName());
        }
        throw errors::RuntimeException(prefixedMessage(kind, message));
    }
}
