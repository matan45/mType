#pragma once
#include <memory>
#include <string>
#include "../../../environment/registry/ClassDefinition.hpp"

namespace environment { class Environment; }

namespace vm::runtime::utils
{
    /**
     * MYT-745: an object can outlive the library that declared its class. It
     * keeps its fields, and what the class inherits from one that is still
     * loaded, but the library's methods have no code any more. A method of the
     * same name in the library loaded since belongs to another class, so the
     * call is an error: an IllegalStateException for a script. Only a box
     * (Int, String, ...) goes on with the box class loaded now.
     */
    class UnloadedClass
    {
    public:
        using ClassDefinition = runtimeTypes::klass::ClassDefinition;

        // Asked before the method `found` runs on an object of `receiverClass`.
        static void requireCallable(const ClassDefinition& receiverClass, const ClassDefinition::MethodLookupResult& found,
                                    const std::shared_ptr<environment::Environment>& env)
        {
            if (receiverClass.isUnloaded())
            {
                requireLoadedOwner(receiverClass, found.definingClassName, found.method->getName(), env);
            }
        }

        // Throws when `owner`, the class among `receiverClass` and its
        // ancestors that declares `methodName`, is unloaded.
        static void requireLoadedOwner(const ClassDefinition& receiverClass, const std::string& owner,
                                       const std::string& methodName,
                                       const std::shared_ptr<environment::Environment>& env);

        // "library 'CellLib', which declared class 'Cell', is no longer loaded".
        static std::string reason(const ClassDefinition& unloaded);

        // ": " and the reason, for a message about an object of `classDef`;
        // empty when that is loaded (or null).
        static std::string because(const ClassDefinition* classDef);
    };
}
