#pragma once
#include <memory>
#include <string>
#include <vector>

namespace ast { class ASTNode; }
namespace environment { class Environment; }

namespace vm::compiler::types
{
    class TypeInferenceEngine;

    /**
     * MYT-734 follow-up: a class that declares `equals(P)` still has Object's
     * `equals(Object)`, as in Java. A call whose argument no overload of the
     * class can take (`p.equals(someObject)`) means that one. It is typed and
     * emitted as a call on an Object receiver, so at run time `equals(P)`
     * answers for a `P` and Object's own equals for anything else.
     */
    class ObjectEqualsFallback
    {
    public:
        // "Object" for such a call, otherwise `receiverType` itself. So for a
        // primitive that no overload of the class takes: Object's equals does
        // not take it either, and the error says to use its box class. An
        // argument of unknown type and a literal null stay with the class:
        // the ordinary checks speak about them.
        static std::string receiverTypeOf(const environment::Environment& env, const TypeInferenceEngine& inference,
                                          const std::string& receiverType, const std::string& methodName,
                                          const std::vector<std::unique_ptr<ast::ASTNode>>& arguments);
    };
}
