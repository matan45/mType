#pragma once

#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

namespace runtimeTypes::klass
{
    class ClassDefinition;
    class MethodDefinition;

    /**
     * MYT-732: the parameter types of a method in the form an override is
     * recognized by. The compiler's override check, the overload set of a class
     * and the run-time call lookup compare these, so that a call runs whatever
     * the check accepted.
     *
     * Spaces do not count, nor does a `?` inside type arguments (MYT-499; but
     * see overriddenOf). The outer `?` of a parameter does. A generic method's
     * own type parameters are written by position ("#0"), so `<A> m(A x)`
     * overrides `<T> m(T x)`.
     */
    class OverrideSignature
    {
    public:
        using Bindings = std::unordered_map<std::string, std::string>;

        // `method`'s signature with `bindings` (the type parameters of its
        // class, as a subclass binds them) applied.
        static std::string of(const MethodDefinition& method, const Bindings& bindings = {});

        // Whether `method` overrides `inherited`, a method of an ancestor whose
        // type parameters are bound as in `bindings` (see
        // ClassDefinition::ancestorTypeBindings). Names are not compared.
        static bool overrides(const MethodDefinition& method, const MethodDefinition& inherited,
                              const Bindings& bindings);

        // The same for a `method` that is inherited too, from a class whose type
        // parameters are bound as in `ownBindings`.
        static bool overrides(const MethodDefinition& method, const Bindings& ownBindings,
                              const MethodDefinition& inherited, const Bindings& bindings);

        // Whether a subclass has `method` too. A private one it has not (MYT-750),
        // but an abstract one, private when it names no access, waits for a body.
        static bool isInherited(const MethodDefinition& method);

        // "Two<T, T>,int" with the types bound, one parameter at a time.
        static std::string bind(const std::string& typeSignature, const Bindings& bindings);

        // Without spaces and nested `?`.
        static std::string canonical(const std::string& typeSignature);

        // Without spaces and any `?`: what a call name is compared by, since it
        // carries no outer `?`.
        static std::string ignoringNullability(const std::string& typeSignature);

        // `method`'s own type parameters -> "#0", "#1". Empty for a method that
        // has none, or was loaded without their names.
        static Bindings positions(const MethodDefinition& method);

        // The same with the `?` of its type arguments: the signature that tells
        // two methods of one class apart.
        static std::string exact(const MethodDefinition& method, const Bindings& bindings = {});

        // The one of `methods`, those of a name in one ancestor, that `method`
        // overrides; null when it overrides none. A class may have two that
        // differ in a `?` inside a type argument only: then it counts.
        static std::shared_ptr<MethodDefinition> overriddenOf(
            const std::vector<std::shared_ptr<MethodDefinition>>& methods, const Bindings& bindings,
            const MethodDefinition& method, const Bindings& ownBindings = {});

        // "Bag<T>,int" as declared, without the `this` that a compiled
        // instance method has and one the language server read has not.
        static std::string declared(const MethodDefinition& method);
    };
}
