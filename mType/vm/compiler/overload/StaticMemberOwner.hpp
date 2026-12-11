#pragma once
#include <memory>
#include <string>

namespace runtimeTypes::klass
{
    class ClassDefinition;
    class MethodDefinition;
}

namespace environment { class Environment; }

namespace vm::compiler::overload
{
    /**
     * MYT-608: a static member binds to the class that declares it, at
     * compile time, as in Java: `Sub::keep(x)` with `keep` declared in Base
     * calls `Base::keep`, and `Sub::COUNT` is `Base::COUNT`. A subclass's own
     * static of the same signature still hides the parent's. The call used to
     * be named after the receiver (`Sub::keep/...$static`), which no function
     * matches at run time, while the compile-time checks walked the parents
     * and accepted it.
     */
    class StaticMemberOwner
    {
    public:
        using ClassPtr = std::shared_ptr<runtimeTypes::klass::ClassDefinition>;
        using MethodPtr = std::shared_ptr<runtimeTypes::klass::MethodDefinition>;

        // The class in `classDef`'s chain that declares the static `method`;
        // nullptr if none does.
        static ClassPtr methodOwner(const ClassPtr& classDef, const MethodPtr& method);

        // "Owner::method/signature$static" for the selected static overload;
        // `receiverName` names it when no class in the chain declares it.
        static std::string mangledName(const ClassPtr& classDef, const std::string& receiverName,
                                       const std::string& methodName, const MethodPtr& method);

        // The class in `classDef`'s chain that declares the static field
        // `fieldName`; nullptr if none does.
        static ClassPtr fieldOwner(const ClassPtr& classDef, const std::string& fieldName);

        // A qualified static field read or written as "Owner::field":
        // "Sub::COUNT" -> "Base::COUNT" when Base declares COUNT. Unchanged
        // when the qualifier declares the field itself or names no class.
        static std::string qualifiedStaticField(const environment::Environment& env,
                                                const std::string& qualifiedName);
    };
}
