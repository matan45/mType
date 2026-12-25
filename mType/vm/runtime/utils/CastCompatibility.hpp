#pragma once
#include <cstddef>
#include <string>

namespace environment { class Environment; }
namespace runtimeTypes::klass { class ClassDefinition; }

namespace vm::runtime::utils
{
    /**
     * MYT-611: whether an object may be cast to a class or interface type.
     *
     * A cast fails when the object provably is not an instance of the target:
     *  - a raw target is reached by the object's class, a superclass or an
     *    implemented interface, as `isClassOf` decides it (so `(Child) parent`
     *    fails; it used to succeed whenever Child extends the object's class);
     *  - a parameterized target also needs the object's type arguments, seen
     *    as the target's class, to equal the target's (invariant), so
     *    `(Box<Num>) boxOfTag` fails; type arguments used to be ignored.
     *
     * A type argument that is not known cannot prove a mismatch: a parameter
     * the running function does not bind, in the target or in an object built
     * as `new Box<T>()` (UNKNOWN_TYPE_ARGUMENT), and every argument of an object
     * that recorded none. MYT-741: only that argument is passed over,
     * the others are compared; one unknown name used to drop them all.
     * `isClassOf` answers false for such types; a cast lets them through.
     */
    class CastCompatibility
    {
    public:
        // `receiverType` is the object's class with its recorded type
        // arguments ("Box<Tag>"); `classDef` is its class.
        static bool canCast(const runtimeTypes::klass::ClassDefinition& classDef,
                            const std::string& receiverType,
                            const std::string& targetType,
                            const environment::Environment* env);

        // MYT-744: the same for a value that is only known to implement an
        // interface: a lambda, by the one it was made for ("Fn<Int, Text>").
        static bool canCastInterface(const std::string& interfaceType, const std::string& targetType,
                                     const environment::Environment* env);

        // Whether two types, spacing aside, are the same as far as they are
        // known: "Pair<Num,T>" and "Pair<Num,Tag>", "T[]" and "Num[]".
        static bool mayBeSameType(const std::string& left, const std::string& right,
                                  const environment::Environment* env);

        // True when `typeName` has a type argument that is unknown, or not a class,
        // an interface or a built-in type: an unsubstituted type parameter.
        static bool hasUnknownTypeArguments(const std::string& typeName,
                                            const environment::Environment* env);

    private:
        // A miss with every argument known is final; with unknown ones it is
        // not. `parameterCount` is that of the class or interface of `type`.
        static bool mayFit(const std::string& type, size_t parameterCount, const std::string& targetType,
                           const environment::Environment* env);
    };
}
