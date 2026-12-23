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
     * types (MemberTypes, erased per D2; a closed view of `Box<Int>`
     * substitutes `T` by `Int`, MYT-551 / MYT-558). The record owns the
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

        /// MYT-558: checked against the declaring view's type arguments
        /// (Box<Int>.set(T) takes an Int); displayName names the view.
        static std::shared_ptr<InvocationPlan> forMethod(ReflectionContext& context, const MethodMirror& method,
                                                         const std::shared_ptr<environment::Environment>& env);

        /// MYT-551: the closed view's type arguments substitute its class's
        /// type parameters (empty for an open class).
        static std::shared_ptr<InvocationPlan> forConstructor(ReflectionContext& context,
                                                              const ConstructorMirror& ctor,
                                                              const std::shared_ptr<environment::Environment>& env);

        /// MYT-557: Array.set's check of an element of type `elementName` (an
        /// array's element type name: "int", "Int", "Animal", "Box<Int>",
        /// "int[]"). A parameterized class is checked by its raw class (the
        /// store's checkStore checks the arguments); a name that is no type
        /// (a type parameter of the generic code that made the array) takes
        /// anything, as the code that made it did. Anything but a primitive
        /// takes null.
        static ParameterCheck forArrayElement(const std::string& elementName,
                                              const std::shared_ptr<environment::Environment>& env);

        /// MYT-730: the check of a script variable declared as `typeName`
        /// ("Item?" takes null): as forArrayElement checks an element.
        static ParameterCheck forDeclaredType(const std::string& typeName,
                                              const std::shared_ptr<environment::Environment>& env);

        /// MYT-553: Field.set's one check, the field's declared type (erased,
        /// as a parameter's); displayName "Box.n".
        static std::shared_ptr<InvocationPlan> forField(ReflectionContext& context, const FieldMirror& field,
                                                        const std::shared_ptr<environment::Environment>& env);

        std::vector<ParameterCheck> parameters;
        std::string displayName;    // "Printer.show(int, Label)", "Box<Int>.set(Int)" or a field's "Box.n"
        std::string declaringName;  // the open declaring class or interface ("Printer", "Box")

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
