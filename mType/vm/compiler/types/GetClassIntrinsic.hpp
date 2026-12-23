#pragma once

#include <memory>
#include "../../../ast/NodeClassesDeclaration.hpp"
#include "../../../constants/StdlibContract.hpp"
#include "../../../errors/SourceLocation.hpp"

namespace environment
{
    class Environment;
}

namespace vm::compiler::types
{
    /**
     * @brief MYT-547: `x.getClass()` is a built-in
     *
     * Every value answers getClass() with its runtime Class (an object or
     * value object its class, a primitive its box class, an array its array
     * Class, a lambda the "lambda" Class). The call compiles to the native
     * __reflect_getClassMirror with the receiver as its argument instead of a
     * method dispatch, so the receiver's static type does not matter (an
     * interface, a type parameter, an array, a lambda), a lambda receiver is
     * never invoked, and no lookup runs. It is typed `Class` whether or not
     * lib/Object.mt is imported. Object.getClass() is final, so no class can
     * declare its own (0-argument) getClass.
     *
     * The program needs lib/reflect's Class. When it does not import it,
     * services::ImplicitReflectionImport adds the import before compilation,
     * or reports that no standard library was found (MYT-718).
     */
    class GetClassIntrinsic
    {
    public:
        static constexpr const char* METHOD = constants::stdlib::reflect::GET_CLASS;
        static constexpr const char* NATIVE = "__reflect_getClassMirror";
        static constexpr const char* RESULT_CLASS = "Class";

        /// `receiver.getClass()` / `receiver?.getClass()`: an instance call
        /// named getClass with no arguments and no type arguments.
        static bool isGetClassCall(const ast::MethodCallNode& node);

        /// lib/reflect's Class is registered (by its name and the field the
        /// engine writes, so a user class named Class does not count).
        static bool reflectionLibraryLoaded(const environment::Environment& env);

        /// Throws the compile error for a getClass() call without lib/reflect.
        /// Reached only when BytecodeCompiler is driven without the import step.
        static void requireReflectionLibrary(const environment::Environment& env, const errors::SourceLocation& location);
    };
}
