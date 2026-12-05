#pragma once
#include <cstddef>
#include <memory>
#include <span>
#include <string>
#include <unordered_map>
#include "../../../value/ValueType.hpp"

namespace runtimeTypes::klass { class ObjectInstance; }
namespace environment::registry { class ClassRegistry; }

namespace vm::runtime::utils
{
    /**
     * Attaches the native SpecializedCollectionStorage to a new HashMap /
     * HashSet whose K (T) binding is Int, Float, Bool or String, or a plain
     * class with 1-4 int fields and synthesized equals/hashCode.
     *
     * Called by every creation path before the constructor runs: the
     * interpreter's NEW_OBJECT / NEW_STACK and VirtualMachine::createObject,
     * which every JIT creation and ScriptAPI::createObject reaches. Before
     * MYT-570 only the interpreter attached a store, so a map created in
     * JIT-compiled code ran the .mt bodies instead.
     */
    class NativeStoreAttacher
    {
    public:
        // `genericTypeBindings` must already be resolved against the creating
        // frame (resolveCreationTypeArgs). `ctorArgs` sets the initial capacity
        // when it is a single positive int.
        static void attachIfEligible(runtimeTypes::klass::ObjectInstance* instance,
                                     const std::string& baseClassName,
                                     const std::unordered_map<std::string, std::string>& genericTypeBindings,
                                     std::span<const value::Value> ctorArgs,
                                     const std::shared_ptr<environment::registry::ClassRegistry>& classRegistry);

        // The store's initial capacity: the constructor's int argument when it
        // is a single positive int, otherwise the .mt default of 32.
        static size_t initialCapacity(std::span<const value::Value> ctorArgs);
    };
}
