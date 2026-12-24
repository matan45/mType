#pragma once
#include <string>

namespace environment { class Environment; }
namespace runtimeTypes::klass { class ClassDefinition; }

namespace vm::runtime::utils
{
    /**
     * MYT-610: the run-time subtype rule behind isClassOf, casts to interface
     * types and the JIT's instanceof. It views the receiver through the same
     * SupertypeProjector the compiler's assignability and implements-checks
     * use, so the interpreter, compiled code and the compiler agree.
     *
     *  - A raw target matches by name anywhere among the receiver's
     *    supertypes (type erasure): `al isClassOf List`, `b isClassOf Box`.
     *  - A parameterized target matches when the receiver, viewed as the
     *    target's class through `extends` / `implements` with each step's
     *    type arguments substituted, has the same arguments:
     *    `nb isClassOf IHolder<Num>` for `NumBase extends Base<Num>` and
     *    `Base<U> implements IHolder<U>`.
     *
     * Names are compared without whitespace ("Pair<Num, Tag>" equals
     * "Pair<Num,Tag>"). The previous walk compared spellings with ", ",
     * matched only the receiver's own type arguments on the superclass chain
     * and substituted a parent's interfaces with the child's bindings.
     */
    class RuntimeSubtypeChecker
    {
    public:
        // `receiverType` is the object's class with its reified type
        // arguments ("Holder<Pair<Num, Tag>>"); `classDef` is its class.
        static bool isInstance(const runtimeTypes::klass::ClassDefinition& classDef,
                               const std::string& receiverType,
                               const std::string& targetType,
                               const environment::Environment* env);

        // The spelling two types are compared by: no whitespace, and no `?` in
        // the type arguments. MYT-499: an inheritance clause keeps
        // `Sink<Apple?>`; objects and type tests do not carry it.
        static std::string comparedName(const std::string& typeName);

        // MYT-544: the same rule from a type name alone, so the source may be
        // an interface ("Comparable<Int>"): reflection's isAssignableFrom.
        static bool isSubtype(const std::string& sourceType,
                              const std::string& targetType,
                              const environment::Environment* env);
    };
}
