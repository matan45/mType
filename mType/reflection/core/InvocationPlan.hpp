#pragma once

#include <cstdint>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>
#include "../../types/UnifiedType.hpp"
#include "../../vm/runtime/utils/CallBoundary.hpp"
#include "../../vm/runtime/utils/ResolvedCallTarget.hpp"

namespace environment
{
    class Environment;
}

namespace runtimeTypes::klass
{
    class ClassDefinition;
}

namespace reflection
{
    class ReflectionContext;
    struct FieldMirror;
    struct MethodMirror;
    struct ConstructorMirror;

    /// MYT-550: one declared parameter, as InvocationBinder checks an argument against it.
    struct ParameterCheck
    {
        vm::runtime::utils::CallBoundary::Slot slot;
        std::string typeName;     // erased: "int", "Int", "Object", "Label", "int[]", "lambda"
        bool nullable = false;    // declared `?`: null is accepted
        bool generic = false;     // a type parameter: a raw primitive is passed raw, as compiled calls do
        bool functional = false;  // a functional interface: a lambda is accepted
    };

    /**
     * @brief MYT-550: what invoking one method or constructor mirror needs,
     * built on its first invoke and kept on the mirror record
     *
     * The parameter checks are read once from the definition's declared
     * types (MemberTypes, erased per D2; a closed constructor view of
     * `Box<Int>` substitutes `T` by `Int`, MYT-551). The record owns the
     * plan, so a rebuild or an unload drops it with the record.
     *
     * The call target is cached for one receiver class (the common case: a
     * Method invoked on objects of one class). It is valid while the VM's
     * program tag is the one it was resolved under (VirtualMachine::
     * isCurrent): loading or unloading a program re-resolves it.
     */
    class InvocationPlan
    {
    public:
        using Substitution = std::unordered_map<std::string, ::types::UnifiedTypePtr>;

        static std::shared_ptr<InvocationPlan> forMethod(ReflectionContext& context, const MethodMirror& method,
                                                         int64_t methodId,
                                                         const std::shared_ptr<environment::Environment>& env);

        /// `substitution`: the closed view's type arguments by parameter name (empty for an open class).
        static std::shared_ptr<InvocationPlan> forConstructor(ReflectionContext& context,
                                                              const ConstructorMirror& ctor,
                                                              const Substitution& substitution,
                                                              const std::shared_ptr<environment::Environment>& env);

        /// MYT-553: Field.set's one check, the field's declared type (erased,
        /// as a parameter's); displayName "Box.n".
        static std::shared_ptr<InvocationPlan> forField(ReflectionContext& context, const FieldMirror& field,
                                                        const std::shared_ptr<environment::Environment>& env);

        std::vector<ParameterCheck> parameters;
        std::string displayName;    // "Printer.show(int, Label)" or a field's "Box.n", for messages
        std::string declaringName;  // the declaring class or interface ("Printer")

        // A constructor's: the class it instantiates and that class's type
        // bindings (T -> "Int" for a Box<Int> view; empty for an open class).
        std::shared_ptr<runtimeTypes::klass::ClassDefinition> instantiated;
        std::unordered_map<std::string, std::string> typeBindings;

        // The cached call target and the receiver class it dispatched for
        // (null: a call that does not dispatch).
        const runtimeTypes::klass::ClassDefinition* cachedReceiver = nullptr;
        vm::runtime::utils::ResolvedCallTarget cachedTarget;
        bool hasTarget = false;

        void forgetTarget() noexcept
        {
            hasTarget = false;
            cachedReceiver = nullptr;
        }
    };
}
