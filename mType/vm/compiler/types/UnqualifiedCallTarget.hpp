#pragma once
#include <cstddef>
#include <optional>
#include <string>
#include "../../../ast/NodeClassesDeclaration.hpp"

namespace environment { class Environment; }

namespace vm::compiler::types
{
    /**
     * MYT-608: an unqualified call inside a class names a static method the
     * way its qualified form does. `keep(x)` in a method of S, where S or an
     * ancestor declares a static `keep` taking one argument, is `S::keep(x)`:
     * the same overload resolution (on the declaring class), type-argument
     * inference and argument checks. It used to compile under the bare name,
     * so a generic `T` stayed unbound and the arguments went unchecked, and an
     * inherited static was "Function 'keep' not found". In an instance method
     * an instance method of the same name and arity still wins (`this.m(x)`).
     */
    class UnqualifiedCallTarget
    {
    public:
        // "S::name" when the call is a static method call; nullopt otherwise
        // (an instance method, a free function, or not inside a method).
        static std::optional<std::string> staticCall(const ast::ClassNode* classNode,
                                                     bool inInstanceMethod,
                                                     bool inStaticMethod,
                                                     const environment::Environment& env,
                                                     const std::string& name,
                                                     size_t argCount);

        // MYT-611: the instance method an unqualified call in an instance
        // method names: `m(x)` is `this.m(x)` when the class being compiled
        // declares an instance `m` of that arity (the compiler's own rule,
        // FunctionCallHelper::emitMethodCallInClassContext). nullptr otherwise.
        static const ast::MethodNode* instanceMethod(const ast::ClassNode* classNode,
                                                     bool inInstanceMethod,
                                                     const std::string& name,
                                                     size_t argCount);

        // MYT-718: `this.name(args)` when an unqualified call in an instance
        // method names an inherited one: the nearest ancestor that declares
        // `name` with this arity (private methods are not inherited), one of
        // Object's methods, or the built-in getClass(). It then compiles and is
        // typed as that call, so it wins over a free function of the same name,
        // as an inherited field does over a global. MYT-752: also when it names
        // a generic method of the class itself, whose type arguments that call
        // binds. nullptr otherwise, also for the class's other methods
        // (instanceMethod above).
        static ast::MethodCallNode* callOnThis(const ast::ClassNode* classNode,
                                               bool inInstanceMethod,
                                               const environment::Environment& env,
                                               ast::FunctionCallNode& call);

        // The name `call` compiles under: "S::name" for a static method call
        // (also with a wrong argument count, when nothing else has the name),
        // the written name for an instance method of the class, otherwise the
        // free function's own name (an import alias is replaced by it).
        static std::string nameOf(const ast::FunctionCallNode& call,
                                  const ast::ClassNode* classNode,
                                  bool inInstanceMethod,
                                  bool inStaticMethod,
                                  const environment::Environment& env);
    };
}
