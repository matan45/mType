#include "GetClassIntrinsic.hpp"
#include "../../../ast/nodes/classes/MethodCallNode.hpp"
#include "../../../constants/StdlibContract.hpp"
#include "../../../environment/Environment.hpp"
#include "../../../environment/registry/ClassDefinition.hpp"
#include "../../../errors/TypeException.hpp"

namespace vm::compiler::types
{
    bool GetClassIntrinsic::isGetClassCall(const ast::MethodCallNode& node)
    {
        return !node.getIsStaticCall() && node.getMethodName() == METHOD && node.getArguments().empty() &&
               !node.hasGenericTypeArguments() && node.getObject() != nullptr;
    }

    bool GetClassIntrinsic::reflectionLibraryLoaded(const environment::Environment& env)
    {
        auto classDef = env.findClass(constants::stdlib::reflect::CLASS);
        return classDef && classDef->hasField(constants::stdlib::reflect::NATIVE_HANDLE);
    }

    void GetClassIntrinsic::requireReflectionLibrary(const environment::Environment& env,
                                                     const errors::SourceLocation& location)
    {
        if (!reflectionLibraryLoaded(env))
        {
            throw errors::TypeException(
                "getClass() returns a Class: import lib/reflect/Class.mt to use it "
                "(import * from \"<path to lib>/reflect/Class.mt\";)",
                location);
        }
    }
}
