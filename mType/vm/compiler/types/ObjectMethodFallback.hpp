#pragma once
#include <cstddef>
#include <string>
#include <vector>
#include "../../../ast/ASTNode.hpp"

namespace environment { class Environment; }

namespace vm::compiler::types
{
    /**
     * MYT-723: every value behind an interface or an array type is an Object,
     * so Object's methods are callable on such a receiver although the type
     * itself declares none of them (as in Java). The call is then typed,
     * checked and emitted as one on an Object receiver ("Object::toString").
     *
     * The qualified name matters at run time: a lambda answers Object's
     * methods only when the call names Object, because an interface may declare
     * a `toString()` of its own that the lambda implements.
     */
    class ObjectMethodFallback
    {
    public:
        // The type whose `methodName` a call on `receiverType` means:
        // "Object" for an array and for the built-in Promise, and for an interface that does not declare the
        // method when Object does; otherwise `receiverType` itself.
        static std::string receiverTypeOf(const environment::Environment& env, const std::string& receiverType,
                                          const std::string& methodName, size_t argCount);

        // Throws when `methodName` on such a receiver is Object's and does not
        // take `argCount` arguments. `receiverTypes` is the receiver's type, or
        // the bounds of its type parameter. Object's built-in definition has no
        // function metadata, so the ordinary check does not see such a call.
        static void requireArgumentCount(const environment::Environment& env,
                                         const std::vector<std::string>& receiverTypes,
                                         const std::string& methodName, size_t argCount,
                                         const ast::SourceLocation& location);

        // The name to call on a receiver typed by a type parameter with these
        // bounds: "Object::<name>" for an Object method no bound declares,
        // otherwise the bare name.
        static std::string callNameOnTypeParameter(const environment::Environment& env,
                                                   const std::vector<std::string>& bounds,
                                                   const std::string& methodName, size_t argCount);
    };
}
