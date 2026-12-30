#pragma once
#include <cstddef>
#include <memory>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>
#include "CompilerContext.hpp"
#include "../../../ast/nodes/classes/MethodCallNode.hpp"
#include "../../../environment/registry/MethodDefinition.hpp"

namespace vm::compiler::visitors
{
    /**
     * The method that `receiver.m<A>(args)` calls, as the static type of the
     * receiver declares it: its parameters, and what the call binds of the type
     * parameters they name. Nothing is known of it when the receiver's type is
     * not known.
     */
    class InstanceCallee
    {
    public:
        using Bindings = std::unordered_map<std::string, std::string>;

        // `receiverType` is "" when it is not known, `callName` the resolved
        // name of the call. Throws a TypeException when the type arguments of
        // the call do not fit the method, or are left out and not known.
        InstanceCallee(const CompilerContext& context, ast::MethodCallNode& call,
                       const std::string& receiverType, const std::string& callName);

        // The class or interface the receiver has: no `?`, no type arguments.
        const std::string& receiverClass() const { return className; }
        bool hasInterfaceReceiver() const { return onInterface; }
        // Whether the call is resolved to a method of a class.
        bool isClassMethod() const;
        // "ArrayList::add/T": under the class that declares the method.
        const std::string& declaringName() const { return declaredName; }
        bool isNative() const { return metadata && metadata->isNative; }

        // The type arguments of the receiver and those of the call, by the
        // names of the type parameters they stand for.
        const Bindings& bindings() const { return typeBindings; }
        // Those of the call alone, written or inferred, also by position ("#0", "#1").
        const std::vector<std::string>& ownTypeArguments() const { return typeArguments; }
        const Bindings& positionalTypeArguments() const { return positional; }
        // MYT-752: what the call gives, when its type arguments are inferred;
        // "" for an object of no known class.
        const std::optional<std::string>& inferredResult() const { return resultType; }

        // What the method takes, seen through the bindings, without `?`. "" or
        // no entry for a parameter that is not known.
        std::vector<types::ExpectedParameter> parameters() const;

    private:
        const CompilerContext& ctx;
        ast::MethodCallNode& node;
        std::string receiver;
        std::string className;
        std::string declaredName;
        bool onInterface;
        const bytecode::BytecodeProgram::FunctionMetadata* metadata = nullptr;
        std::shared_ptr<runtimeTypes::klass::MethodDefinition> definition;
        Bindings typeBindings;
        std::vector<std::string> typeArguments;
        // What is known of them when they are none, "" for one left to a lambda.
        std::vector<std::string> partlyBound;
        Bindings positional;
        std::optional<std::string> resultType;

        void findDeclaration();
        void bindTypeArguments();
        void requireTypeArgumentCount(size_t declared) const;
        // MYT-752: the written type arguments, or the inferred ones as for a
        // function, within their bounds (MYT-43). None when one of them is
        // left to a lambda, or for an object of a primitive.
        std::vector<std::string> givenTypeArguments();
        static bool isPrimitive(const std::string& type, const Bindings& byName);
        // Whether an interface's method gives a T that is an int, for an
        // Object: the program may have no class Int to box it.
        bool isObjectOfPrimitive(const std::string& returnType, const Bindings& byName) const;
        // Whether an interface's method gives a `Box<T>` of a primitive: the
        // object says nothing of its T then, and fits a `Box<Int>`.
        bool holdsPrimitive(const std::string& returnType, const Bindings& byName) const;
        // Of a class's method.
        std::vector<std::string> declaredParameterTypes() const;
        bool declaresNullable(size_t position) const;
        std::vector<std::string> ownTypeParameters() const;
    };
}
