#pragma once

#include <optional>
#include <string>

namespace runtimeTypes::klass { class ClassDefinition; class ObjectInstance; }

namespace vm::runtime::utils
{
    /**
     * The type argument `receiver` binds to `parameter` of `ownerName`, an
     * ancestor of its class: through each `extends` clause in between
     * (`Swap<A, B> extends Pair<B, A>`: Pair's first is Swap's B). A method the
     * class inherits names the type parameters of the class that declares it.
     *
     * nullopt when the parameter is not bound: a raw `extends`, a receiver
     * without type arguments, or an owner that is not an ancestor.
     */
    std::optional<std::string> inheritedTypeArgument(const runtimeTypes::klass::ObjectInstance& receiver,
                                                     const std::string& ownerName, const std::string& parameter);
}
