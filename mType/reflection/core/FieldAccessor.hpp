#pragma once

#include <cstdint>
#include <memory>
#include <string>
#include "../../value/ValueType.hpp"

namespace environment
{
    class Environment;
    struct NativeContext;
}

namespace runtimeTypes::klass
{
    class ClassDefinition;
}

namespace reflection
{
    class ReflectionContext;
    class InvocationPlan;
    struct ParameterCheck;
    struct FieldMirror;

    /**
     * @brief MYT-553: Field.get and Field.set, every check before the access
     *
     * Order: access first (a private or protected field needs
     * setAccessible(true); without caller context protected access cannot be
     * verified). A write then applies the final rule (Java): an instance
     * final needs setAccessible(true); a static final is never written,
     * because its class initializer owns it and annotation arguments fold
     * its value at compile time. Then the receiver, then the value.
     *
     * Static field: the receiver is ignored (Java). The value lives on the
     * FieldDefinition, where GET_STATIC, SET_STATIC and the JIT read it.
     *
     * Instance field: a null receiver is an IllegalArgumentException; the
     * receiver must be an instance of the declaring class (a raw primitive is
     * boxed first, as a compiled call boxes it). The slot is the declaring
     * class's own, so the mirror of a shadowed `Base.tag` reads and writes
     * Base's slot, as `super.tag` does. A value object can be read; writing
     * one raises UnsupportedOperationException (value objects are copied, so
     * the write would be lost).
     *
     * The value is converted as an invoke argument is (InvocationBinder::
     * convert against the field's erased declared type, InvocationPlan::
     * forField): `int` widens to `float`, `int` and `Int` box and unbox,
     * a lambda fits the interface it was made for, null only for a field
     * declared `?`. Anything else is an IllegalArgumentException and the field
     * keeps its value.
     */
    class FieldAccessor
    {
    public:
        static value::Value read(environment::NativeContext& ctx, ReflectionContext& context,
                                 const FieldMirror& field, const value::Value& receiver, bool accessible);

        static void write(environment::NativeContext& ctx, ReflectionContext& context, const FieldMirror& field,
                          const value::Value& receiver, const value::Value& newValue, bool accessible);

        /**
         * @brief MYT-658: `newValue` as the field `name` of the object `self`
         * stores it, by the value rule above and nothing else
         *
         * For VirtualMachine::setField (ScriptAPI, plugin objSet), which is
         * host access: it reaches fields of any access level and has its own
         * final rule. A VOID value counts as null, so a store never leaves a
         * final field looking unassigned. A field reflection does not know
         * takes the value unchanged.
         */
        static value::Value convertForStore(const std::shared_ptr<environment::Environment>& env,
                                            const value::Value& self, const std::string& name,
                                            const value::Value& newValue);

        /**
         * @brief MYT-730: the same for the static field `name` that `cls`
         * declares (VirtualMachine::setStaticField, ScriptAPI)
         */
        static value::Value convertForStaticStore(const std::shared_ptr<environment::Environment>& env,
                                                  const std::shared_ptr<runtimeTypes::klass::ClassDefinition>& cls,
                                                  const std::string& name, const value::Value& newValue);

        /**
         * @brief MYT-730: the same for the script variable `name` declared as
         * `declaredType` ("int", "Item?"; ScriptAPI::setVariable). An empty
         * type (a variable of the host) takes any value.
         */
        static value::Value convertForVariable(const std::shared_ptr<environment::Environment>& env,
                                               const std::string& name, const std::string& declaredType,
                                               const value::Value& newValue);

    private:
        static value::Value convertForClass(const std::shared_ptr<environment::Environment>& env,
                                            ReflectionContext& context, int64_t classHandle,
                                            const std::string& name, const value::Value& newValue);
        static const InvocationPlan& planOf(environment::NativeContext& ctx, ReflectionContext& context,
                                            const FieldMirror& field);
        static void requireAccess(environment::NativeContext& ctx, const FieldMirror& field, bool accessible);
        static void requireWritable(environment::NativeContext& ctx, const InvocationPlan& plan,
                                    const FieldMirror& field, bool accessible);
        static value::Value receiverOf(environment::NativeContext& ctx, ReflectionContext& context,
                                       const FieldMirror& field, const InvocationPlan& plan,
                                       const value::Value& receiver, const char* verb);
        static value::Value converted(environment::NativeContext& ctx, const InvocationPlan& plan,
                                      const value::Value& newValue);
        /// `kind` and `name` name the place in the message ("field ", "Box.n").
        static value::Value converted(environment::NativeContext& ctx, const ParameterCheck& check,
                                      const char* kind, const std::string& name, const value::Value& newValue);
    };
}
