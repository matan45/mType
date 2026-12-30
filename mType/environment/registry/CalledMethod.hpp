#pragma once

#include <string>
#include <vector>
#include "SignatureUtils.hpp"
#include "../../ast/GenericTypeParameter.hpp"
#include "../../types/TypeConversionUtils.hpp"

namespace environment { class Environment; }

namespace runtimeTypes::klass
{
    /**
     * MYT-750: the method a compiled call names, "Shelf::take/Bag<T>": the class
     * or interface that declares it, and its parameter types as declared there.
     */
    struct CalledMethod
    {
        std::string declaringType;  // empty for a name without one
        std::string name;
        std::string signature;      // without spaces

        explicit CalledMethod(const std::string& callName);

        // The one of `members` (methods or constructors of one name) that a
        // call with these parameter types means: the one declared so, else the
        // one that differs in a `?` only. A call name has no outer `?`, and a
        // library may have changed one inside a type argument since the call
        // was compiled. Null when there is none.
        template <typename Members, typename SignatureOf>
        static const typename Members::value_type* find(const Members& members, const std::string& signature,
                                                        SignatureOf signatureOf)
        {
            for (const auto& member : members)
            {
                if (signatureOf(member) == signature) return &member;
            }
            using ::types::TypeConversionUtils;
            const std::string wanted = SignatureUtils::signatureType(TypeConversionUtils::canonicalTypeName(signature));
            const std::string plain = SignatureUtils::withoutNullability(wanted);
            const typename Members::value_type* found = nullptr;
            for (const auto& member : members)
            {
                const std::string declared = TypeConversionUtils::canonicalTypeName(signatureOf(member));
                if (declared == wanted) return &member;
                if (!found && SignatureUtils::withoutNullability(declared) == plain) found = &member;
            }
            return found;
        }

        // Whether these are the types of the call. A `?` does not count.
        bool spells(const std::string& declared) const;

        // `declared` with the call's names for `typeParameters` when they are the
        // same types then: a library may have been compiled with another text of
        // the class ("Labelled<E>", MYT-718). Empty when they are not.
        std::string renamed(const std::string& declared, const std::vector<ast::GenericTypeParameter>& typeParameters,
                            const environment::Environment& environment) const;
    };
}
