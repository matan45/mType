#pragma once
#include <string>

namespace environment { class Environment; }

namespace types
{
    /**
     * MYT-724: the built-in Promise<T> of the async functions. It has no class
     * definition, so the places that ask "is this type a Promise" share this
     * answer: a class or interface the program declares under that name wins.
     * A promise is an Object, and Object's methods are its only members.
     */
    class BuiltinPromise
    {
    public:
        // Whether `typeName` ("Promise", "Promise<Done>", "Promise<Done>?")
        // names the built-in type in `env`.
        static bool isNamedBy(const std::string& typeName, const environment::Environment* env);

        // Whether a promise is an instance of `typeName`: Object, or the
        // built-in Promise with any argument (a promise records no T).
        static bool isInstanceOf(const std::string& typeName, const environment::Environment* env);

        // The class a method call on a receiver of type `typeName` is looked
        // up in: Object for a promise, else `typeName` itself.
        static std::string memberClass(const std::string& typeName, const environment::Environment* env);
    };
}
