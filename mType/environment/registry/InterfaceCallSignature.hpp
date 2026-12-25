#pragma once

#include <optional>
#include <string>
#include <unordered_map>

namespace environment { class Environment; }

namespace runtimeTypes::klass
{
    class ClassDefinition;
    struct MethodSignature;

    /**
     * MYT-750: the parameter types a call through an interface is named by.
     * The call names the interface that declares the method, "Sink::put/T"; a
     * class that implements Sink<Apple> answers it with its put(Apple).
     */
    class InterfaceCallSignature
    {
    public:
        // "T" or "Bag<T>,int", as the interface declares them, without `?`.
        static std::string declared(const MethodSignature& method);

        // The same with `bindings` applied to the interface's type parameters and
        // the method's own ones by position (OverrideSignature::of).
        static std::string bound(const MethodSignature& method, std::unordered_map<std::string, std::string> bindings);

        // The same with the type parameters of `interfaceName` bound as
        // `receiver` implements it, and the method's own ones by position
        // (OverrideSignature). nullopt when the interface has no such method.
        static std::optional<std::string> seenBy(const ClassDefinition& receiver, const std::string& interfaceName,
                                                 const std::string& methodName, const std::string& typeSignature,
                                                 const environment::Environment& environment);
    };
}
