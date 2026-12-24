#include "ClassCompiler.hpp"
#include "ExpectedTypeScope.hpp"
#include "NumericWidening.hpp"
#include "BoxUnboxing.hpp"
#include <cstddef>
#include <cstdint>
#include <set>
#include "GenericScopeHelper.hpp"
#include "ValueFieldWriteBack.hpp"
#include "../types/BoxOperatorPlan.hpp"
#include "../types/DeclaredMethods.hpp"
#include "../types/ObjectEqualsFallback.hpp"
#include "../types/ObjectMethodFallback.hpp"
#include "../validation/CompileTimeValidator.hpp"
#include "../../../environment/registry/SignatureUtils.hpp"
#include "../../../types/TypeConversionUtils.hpp"
#include "../../bytecode/OpCode.hpp"
#include "../../../errors/TypeException.hpp"
#include "../../../ast/nodes/expressions/VariableNode.hpp"

namespace vm::compiler::visitors
{
    void ClassCompiler::emitBindTypeArgsForMethodCall(
        ast::ASTNode* node,
        const std::unordered_map<std::string, std::string>& bindings)
    {
        // MYT-228: stage method-level type-parameter bindings into
        // ExecutionContext::pendingTypeArgs. The next pushCallFrame
        // (triggered by the terminal CALL_*) consumes them into the new
        // frame's typeArgBindings. Shared with FunctionCallHelper
        // (GenericScopeHelper.hpp).
        emitBindTypeArgs(ctx, node, bindings);
    }

    std::unordered_map<std::string, std::string> ClassCompiler::staticCallTypeArgBindings(
        ast::MethodCallNode* node,
        const bytecode::BytecodeProgram::FunctionMetadata* methodMetadata,
        const std::string& className,
        const std::string& methodName) const
    {
        std::unordered_map<std::string, std::string> bindings;
        if (!node->hasGenericTypeArguments())
        {
            return bindings;
        }

        std::vector<std::string> genericParamNames;
        if (methodMetadata && !methodMetadata->genericTypeParameters.empty())
        {
            genericParamNames = methodMetadata->genericTypeParameters;
        }
        else if (auto classDef = ctx.env->findClass(className))
        {
            if (auto methodDef = classDef->getMethod(methodName))
            {
                for (const auto& p : methodDef->getGenericTypeParameters())
                {
                    genericParamNames.push_back(p.name);
                }
            }
        }

        const auto& typeArgs = node->getGenericTypeArguments();
        for (size_t i = 0; i < genericParamNames.size() && i < typeArgs.size(); ++i)
        {
            bindings[genericParamNames[i]] = typeArgs[i];
        }
        return bindings;
    }

    void ClassCompiler::validateReceiverMethodExists(const std::string& objectClassName,
                                                     const std::string& methodName,
                                                     size_t argCount,
                                                     const ast::SourceLocation& location)
    {
        if (objectClassName.empty() || !ctx.compileTimeValidator)
        {
            return;
        }

        // "Box<String>?" -> "Box"
        std::string baseClassName = ::types::TypeConversionUtils::extractBaseTypeName(
            ::types::TypeConversionUtils::stripNullable(objectClassName));

        // MYT-534: a type parameter declared in scope is not a registry class;
        // the call resolves by name on the receiver's runtime class. It may
        // name what every such class has: a method of a bound or of Object.
        // The validator's own single-letter skip stays as the fallback for
        // parameter names that leak out of their declaring scope.
        if (isTypeParamInScope(ctx, baseClassName))
        {
            validateTypeParameterMethod(baseClassName, methodName, argCount, location);
            return;
        }

        ctx.compileTimeValidator->validateInstanceMethodExists(baseClassName, methodName, argCount, location);
    }

    std::string ClassCompiler::resolveInstanceCallName(ast::MethodCallNode* node, const std::string& receiverType)
    {
        const std::string& methodName = node->getMethodName();
        const size_t argCount = node->getArguments().size();
        const std::string receiverName = ::types::TypeConversionUtils::stripNullable(receiverType);
        const bool isTypeParameter = isTypeParamInScope(ctx, receiverName);
        const std::vector<std::string> receiverTypes = isTypeParameter
            ? typeParamBoundsInScope(ctx, receiverName) : std::vector<std::string>{receiverName};
        types::ObjectMethodFallback::requireArgumentCount(*ctx.env, receiverTypes, methodName, argCount,
                                                          node->getLocation());
        if (isTypeParameter)
        {
            // Not the overloads of a class that happens to have its name.
            return types::ObjectMethodFallback::callNameOnTypeParameter(*ctx.env, receiverTypes, methodName, argCount);
        }
        return overloadResolver->resolveInstanceMethodOverload(
            receiverType, methodName, node->getArguments(), node->getLocation(), node->getGenericTypeArguments());
    }

    void ClassCompiler::validateTypeParameterMethod(const std::string& typeParameter,
                                                    const std::string& methodName,
                                                    size_t argCount,
                                                    const ast::SourceLocation& location)
    {
        using Declared = types::DeclaredMethods::Result;
        const auto bounds = typeParamBoundsInScope(ctx, typeParameter);
        const Declared declared = types::DeclaredMethods::byBounds(*ctx.env, bounds, methodName, argCount);
        if (declared == Declared::Yes)
        {
            return;
        }
        std::string boundNames;
        for (const auto& bound : bounds)
        {
            boundNames += (boundNames.empty() ? "" : " & ") + bound;
        }
        const std::string typeText = "type parameter '" + typeParameter + "' (bound: " +
                                     (boundNames.empty() ? "Object" : boundNames) + ")";
        throw errors::TypeException(
            declared == Declared::No
                ? "Method '" + methodName + "' not found on " + typeText
                : "Method '" + methodName + "' on " + typeText + " does not take " +
                      std::to_string(argCount) + " argument(s)",
            location);
    }

    void ClassCompiler::validatePrimitiveReceiverMethod(ast::MethodCallNode* node)
    {
        const std::string boxClass =
            types::boxOfPrimitive(ctx.typeInference.inferExpressionType(node->getObject()));
        if (boxClass.empty() || !ctx.env->findClass(boxClass))
        {
            return;  // no primitive, or its box is not imported: the call says so when it runs
        }
        const auto& arguments = node->getArguments();
        const std::string& methodName = node->getMethodName();
        types::ObjectMethodFallback::requireArgumentCount(*ctx.env, {boxClass}, methodName, arguments.size(),
                                                          node->getLocation());
        validateReceiverMethodExists(boxClass, methodName, arguments.size(), node->getLocation());
        if (types::ObjectEqualsFallback::receiverTypeOf(*ctx.env, ctx.typeInference, boxClass, methodName,
                                                        arguments) != boxClass)
        {
            return;  // Object's equals, which takes any object
        }
        const std::string resolved = overloadResolver->resolveInstanceMethodOverload(
            boxClass, methodName, arguments, node->getLocation(), node->getGenericTypeArguments());
        if (resolved.find("::") != std::string::npos)
        {
            paramValidator->validateMethodParameters(methodName, resolved, arguments, node->getLocation());
        }
    }

    void ClassCompiler::compileStaticMethodCall(ast::MethodCallNode* node)
    {
        std::string methodName = node->getMethodName();
        const auto& arguments = node->getArguments();
        {
            // Static method call: ClassName::methodName(args) or this::methodName(args)

            // Build fully qualified method name
            std::string className;
            auto* objectNode = node->getObject();
            if (auto* varNode = dynamic_cast<ast::VariableNode*>(objectNode))
            {
                className = varNode->getName();
                // If using "this::", replace with actual class name
                if (className == "this" && ctx.currentClassNode)
                {
                    className = ctx.currentClassNode->getClassName();
                }
            }
            std::string qualifiedName = className + "::" + methodName;

            // Resolve method overload to get mangled name. Forward explicit generic
            // type arguments (MYT-224) so the resolver can substitute them into
            // declared parameter types before the unification check.
            std::string resolvedMethodName = overloadResolver->resolveStaticMethodOverload(
                className, methodName, arguments, node->getLocation(), node->getGenericTypeArguments());

            // PHASE 4: Validate generic type arguments
            if (node->hasGenericTypeArguments())
            {
                const auto& typeArgs = node->getGenericTypeArguments();

                // Generic type arguments must be object types, not primitives
                for (const auto& typeArg : typeArgs)
                {
                    if (typeArg == "int" || typeArg == "float" || typeArg == "string" ||
                        typeArg == "bool" || typeArg == "void")
                    {
                        throw errors::TypeException(
                            "Generic type argument '" + typeArg + "' is a primitive type. " +
                            "Generics only support object types. Use wrapper classes instead:\n" +
                            "  - Use 'Int' instead of 'int'\n" +
                            "  - Use 'Float' instead of 'float'\n" +
                            "  - Use 'Bool' instead of 'bool'\n" +
                            "  - Use 'String' instead of 'string'",
                            node->getLocation()
                        );
                    }
                }

                // MYT-284: Validate against the full overload set, not a single
                // by-name registry lookup. The resolver filters by declared-type-arg
                // arity; here we only need to confirm some overload accepts the count.
                auto classDef = ctx.env->findClass(className);
                if (classDef) {
                    auto overloads = classDef->getAllStaticMethodOverloadsInHierarchy(methodName);
                    if (!overloads.empty()) {
                        bool anyGeneric = false;
                        bool arityMatches = false;
                        std::vector<size_t> declaredCounts;
                        declaredCounts.reserve(overloads.size());
                        for (const auto& overload : overloads) {
                            const auto& genericParams = overload->getGenericTypeParameters();
                            if (!genericParams.empty()) {
                                anyGeneric = true;
                            }
                            declaredCounts.push_back(genericParams.size());
                            if (genericParams.size() == typeArgs.size()) {
                                arityMatches = true;
                            }
                        }

                        if (!anyGeneric) {
                            throw errors::TypeException(
                                "Method '" + qualifiedName + "' is not generic but used with type arguments",
                                node->getLocation()
                            );
                        }

                        if (!arityMatches) {
                            std::set<size_t> uniqueCounts(declaredCounts.begin(), declaredCounts.end());
                            std::string expectedList;
                            bool first = true;
                            for (size_t c : uniqueCounts) {
                                if (!first) expectedList += " or ";
                                expectedList += std::to_string(c);
                                first = false;
                            }
                            throw errors::TypeException(
                                "Method '" + qualifiedName + "' expects " +
                                expectedList +
                                " type argument(s) but " + std::to_string(typeArgs.size()) + " provided",
                                node->getLocation()
                            );
                        }
                    }
                }
            }

            // Validate static method exists at compile time
            if (ctx.compileTimeValidator)
            {
                ctx.compileTimeValidator->validateStaticMethodExists(className, methodName, arguments.size(), node->getLocation());
            }

            // MYT-602: the resolved overload's metadata (the bare "Cls::m"
            // alias is the last overload registered), and the method's
            // bindings visible while its arguments are checked and boxed: an
            // unbound T would reject `S::m<Int>(5)`.
            // A library's method has no metadata and is read from its class.
            std::string metadataName = resolvedMethodName;
            const auto* methodMetadata = ctx.program.getFunction(metadataName);
            if (!methodMetadata)
            {
                runtimeTypes::klass::SignatureUtils::ensureStaticSuffix(metadataName);
                methodMetadata = ctx.typeInference.classMethodSignature(metadataName, arguments.size());
            }
            if (!methodMetadata)
            {
                metadataName = qualifiedName;
                methodMetadata = ctx.program.getFunction(metadataName);
            }
            const auto bindings = staticCallTypeArgBindings(node, methodMetadata, className, methodName);
            if (!bindings.empty())
            {
                ctx.pushGenericTypeBindings(bindings);
            }

            // Validate parameter count and types
            paramValidator->validateMethodParameters(qualifiedName, metadataName, arguments, node->getLocation());

            // Push all arguments onto stack (with auto-boxing if needed)
            for (size_t i = 0; i < arguments.size(); ++i)
            {
                bool autoBoxed = false;

                if (methodMetadata && !methodMetadata->isNative)
                {
                    // For instance methods, parameterTypes[0] is 'this', so offset by 1
                    size_t paramOffset = (!methodMetadata->isStatic && !methodMetadata->parameterTypes.empty()) ? 1 : 0;

                    if (i + paramOffset < methodMetadata->parameterTypes.size())
                    {
                        std::string expectedType = methodMetadata->parameterTypes[i + paramOffset];
                        expectedType = ctx.resolveGenericType(expectedType);
                        autoBoxed = tryAutoBoxArgument(arguments[i].get(), expectedType);
                    }
                }

                if (!autoBoxed)
                {
                    std::string expectedType;
                    if (methodMetadata && !methodMetadata->isNative)
                    {
                        size_t paramOffset = (!methodMetadata->isStatic && !methodMetadata->parameterTypes.empty()) ? 1 : 0;
                        if (i + paramOffset < methodMetadata->parameterTypes.size())
                        {
                            expectedType = ctx.resolveGenericType(methodMetadata->parameterTypes[i + paramOffset]);
                        }
                    }
                    {
                        ExpectedTypeScope scope(ctx, ExpectedTypeScope::forArgument(ctx, arguments[i].get(), expectedType));
                        arguments[i]->accept(ctx.visitor);
                    }
                    // MYT-649: a box argument to a primitive parameter arrives unboxed.
                    BoxUnboxing::unboxTo(ctx, expectedType, arguments[i].get());
                    // MYT-606: an int argument to a float parameter is a float.
                    NumericWidening::widenTo(ctx, expectedType, arguments[i].get());
                }
            }

            if (!bindings.empty())
            {
                ctx.popGenericTypeBindings();
            }

            // MYT-228: stage method-level type-arg bindings into the next frame
            // so `obj isClassOf T` and `(T)cast` in the callee resolve correctly.
            emitBindTypeArgsForMethodCall(node, bindings);

            // MYT-197: $static suffix must live in the constant pool — the
            // runtime CALL_STATIC handler no longer appends it.
            runtimeTypes::klass::SignatureUtils::ensureStaticSuffix(resolvedMethodName);
            size_t methodNameIndex = ctx.program.getConstantPool().addString(resolvedMethodName);
            ctx.emitter.emitWithLocation(bytecode::OpCode::CALL_STATIC,
                             static_cast<uint64_t>(methodNameIndex),
                             static_cast<uint64_t>(arguments.size()), node);
        }
    }

    // MYT-631: `p.bump()` where bump assigns a field of `this` and p is a
    // value object. The call runs on an instance of p's value; afterwards the
    // instance is turned back into a value object and stored where p came
    // from, as `p.x = v` is (MYT-612). It used to be dropped, so the call
    // changed nothing the caller could see.
    void ClassCompiler::compileInstanceCallWithWriteBack(ast::MethodCallNode* node)
    {
        ValueFieldWriteBack writeBack(ctx);
        if (!writeBack.appliesToCall(node))
        {
            compileInstanceMethodCall(node);
            return;
        }
        writeBack.emitCall(node, [this, node] {
            // The receiver is on the stack: compile the arguments and the call.
            ctx.receiverOnStackCall = node;
            compileInstanceMethodCall(node);
        });
    }
}
