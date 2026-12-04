#pragma once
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
     * Type arguments that are not known cannot prove a mismatch, so they fall
     * back to the raw rule: a target written in generic code
     * (`(StreamImpl<R>) s`) names the parameter, and so does an object built
     * as `new Box<T>()` where the creating frame does not bind T (MYT-612:
     * where it does, the object records the bound argument, e.g. `Box<Num>`;
     * utils::resolveCreationTypeArgs). `isClassOf` answers false for those; a
     * cast lets them through.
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

        // True when `typeName` has a type argument that is not a class, an
        // interface or a primitive: an unsubstituted type parameter.
        static bool hasUnknownTypeArguments(const std::string& typeName,
                                            const environment::Environment* env);
    };
}
