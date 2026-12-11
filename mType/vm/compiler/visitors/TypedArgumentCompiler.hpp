#pragma once
#include <memory>
#include <string>
#include <vector>
#include "CompilerContext.hpp"
#include "../../../ast/ASTNode.hpp"
#include "../../../ast/nodes/classes/ClassNode.hpp"
#include "../../../environment/registry/ClassDefinition.hpp"

namespace vm::compiler::visitors
{
    /**
     * MYT-606: compiles call arguments against the callee's declared
     * parameter types, for the calls that used to compile them untyped:
     * `super(...)` / `this(...)` constructor calls, `super.m(...)` and
     * unqualified method calls inside a class. An int argument for a float
     * parameter is widened, and an array literal is built with the
     * parameter's element type, as for other calls.
     *
     * The parameter types come from the single overload taking that many
     * arguments; with none or several, the arguments compile as before
     * (widening could otherwise change which overload runs).
     */
    class TypedArgumentCompiler
    {
    public:
        using Arguments = std::vector<std::unique_ptr<ast::ASTNode>>;
        using ClassPtr = std::shared_ptr<runtimeTypes::klass::ClassDefinition>;

        // `parameterTypes` may be empty (unknown callee).
        static void compile(CompilerContext& ctx, const Arguments& arguments,
                            const std::vector<std::string>& parameterTypes);

        // The single constructor of `classDef` taking `argCount` arguments.
        static std::vector<std::string> constructorParameters(const ClassPtr& classDef, size_t argCount);

        // The single method `name` (instance or static) taking `argCount`
        // arguments, from the nearest class in `classDef`'s parent chain
        // that declares the name.
        static std::vector<std::string> methodParameters(const ClassPtr& classDef, const std::string& name,
                                                         size_t argCount);

        // The same for the class being compiled, from its AST (its own
        // registry entry is not complete while its bodies compile).
        static std::vector<std::string> classNodeMethodParameters(ast::ClassNode* classNode, const std::string& name,
                                                                  size_t argCount, bool isStatic);
    };
}
