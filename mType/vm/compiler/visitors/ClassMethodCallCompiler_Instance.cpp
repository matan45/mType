#include "ClassCompiler.hpp"
#include "ExpectedTypeScope.hpp"
#include "NumericWidening.hpp"
#include "BoxUnboxing.hpp"
#include <cstddef>
#include <cstdint>
#include "../validation/CompileTimeValidator.hpp"
#include "../../../types/BuiltinPromise.hpp"
#include "../../../types/TypeConversionUtils.hpp"
#include "../../bytecode/OpCode.hpp"
#include "../optimization/PrimitiveMethodOptimizer.hpp"
#include "../types/SupertypeProjector.hpp"
#include "../types/ReflectForwarderIntrinsic.hpp"
#include "../types/ObjectMethodFallback.hpp"
#include "GenericScopeHelper.hpp"
#include "../../../errors/TypeException.hpp"

namespace vm::compiler::visitors
{
    namespace
    {
        bool isInterfaceReceiver(const CompilerContext& ctx, const std::string& baseClassName)
        {
            return !baseClassName.empty() && !ctx.env->findClass(baseClassName) &&
                   ctx.env->findInterface(baseClassName) != nullptr;
        }

        // MYT-724: Object's methods are the only members of the built-in
        // Promise. Refused here, so that the error names Promise, not Object.
        void requirePromiseMember(const CompilerContext& ctx, const std::string& receiverType,
                                  const ast::MethodCallNode& node)
        {
            if (!::types::BuiltinPromise::isNamedBy(receiverType, ctx.env.get()))
            {
                return;
            }
            auto objectClass = ctx.env->findClass("Object");
            if (objectClass && objectClass->getAllInstanceMethodOverloads(node.getMethodName()).empty())
            {
                throw errors::TypeException("Instance method '" + node.getMethodName() +
                                                "' not found in class 'Promise' or its parent classes",
                                            node.getLocation());
            }
        }
    }

    void ClassCompiler::compileInstanceMethodCall(ast::MethodCallNode* node)
    {
        // MYT-631: see compileInstanceCallWithWriteBack.
        const bool receiverOnStack = ctx.receiverOnStackCall == node;
        ctx.receiverOnStackCall = nullptr;

        std::string methodName = node->getMethodName();
        const auto& arguments = node->getArguments();
        {
            // Instance method call: object.methodName(args)

            // Infer the class of the object for type checking
            // (MYT-723, MYT-724: Object, for its methods on an interface, array or promise).
            const std::string receiverType = ctx.typeInference.inferExpressionClassName(node->getObject());
            requirePromiseMember(ctx, receiverType, *node);
            std::string objectClassName = types::ObjectMethodFallback::receiverTypeOf(
                *ctx.env, receiverType, methodName, arguments.size());

            // Resolve method overload to get mangled name (if class known)
            std::string resolvedMethodName = methodName;
            if (!objectClassName.empty())
            {
                resolvedMethodName = overloadResolver->resolveInstanceMethodOverload(
                    objectClassName, methodName, arguments, node->getLocation(),
                    node->hasGenericTypeArguments(), node->getGenericTypeArguments().size());

                const std::string receiverName = ::types::TypeConversionUtils::stripNullable(objectClassName);
                const bool isTypeParameter = isTypeParamInScope(ctx, receiverName);
                const std::vector<std::string> receiverTypes = isTypeParameter
                    ? typeParamConstraintsInScope(ctx, receiverName) : std::vector<std::string>{receiverName};
                types::ObjectMethodFallback::requireArgumentCount(*ctx.env, receiverTypes, methodName,
                                                                  arguments.size(), node->getLocation());
                if (isTypeParameter)
                {
                    resolvedMethodName = types::ObjectMethodFallback::callNameOnTypeParameter(
                        *ctx.env, receiverTypes, methodName, arguments.size());
                }
            }

            // Extract generic type bindings from objectClassName if it's a generic instantiation
            // E.g., "Box<String>" -> push {T: String} onto the binding stack
            std::unordered_map<std::string, std::string> genericBindings;
            if (objectClassName.find('<') != std::string::npos)
            {
                size_t angleStart = objectClassName.find('<');
                size_t angleEnd = objectClassName.rfind('>');
                if (angleEnd != std::string::npos && angleEnd > angleStart)
                {
                    std::string baseClassName = objectClassName.substr(0, angleStart);
                    std::string typeArgsStr = objectClassName.substr(angleStart + 1, angleEnd - angleStart - 1);

                    // Look up the base class OR interface to get its generic parameter names
                    auto classDef = ctx.env->findClass(baseClassName);
                    auto interfaceDef = ctx.env->findInterface(baseClassName);

                    std::vector<ast::GenericTypeParameter> genericParams;
                    bool isGenericType = false;

                    if (classDef && classDef->isGeneric())
                    {
                        genericParams = classDef->getGenericParameters();
                        isGenericType = true;
                    }
                    else if (interfaceDef && interfaceDef->isGeneric())
                    {
                        genericParams = interfaceDef->getGenericParameters();
                        isGenericType = true;
                    }

                    if (isGenericType)
                    {
                        // Parse type arguments (e.g., "String" or "String, Int")
                        std::vector<std::string> typeArgs;
                        size_t start = 0;
                        size_t depth = 0;
                        for (size_t i = 0; i < typeArgsStr.length(); ++i)
                        {
                            if (typeArgsStr[i] == '<') depth++;
                            else if (typeArgsStr[i] == '>') depth--;
                            else if (typeArgsStr[i] == ',' && depth == 0)
                            {
                                std::string arg = typeArgsStr.substr(start, i - start);
                                arg.erase(0, arg.find_first_not_of(" \t"));
                                arg.erase(arg.find_last_not_of(" \t") + 1);
                                typeArgs.push_back(arg);
                                start = i + 1;
                            }
                        }
                        std::string arg = typeArgsStr.substr(start);
                        arg.erase(0, arg.find_first_not_of(" \t"));
                        arg.erase(arg.find_last_not_of(" \t") + 1);
                        if (!arg.empty())
                        {
                            typeArgs.push_back(arg);
                        }

                        // Create bindings: T -> String, etc.
                        for (size_t i = 0; i < genericParams.size() && i < typeArgs.size(); ++i)
                        {
                            genericBindings[genericParams[i].name] = typeArgs[i];
                        }
                    }
                }
            }

            // MYT-620: a method the receiver's class inherits is declared by an
            // ancestor, and its function metadata is registered under that
            // class ("ArrayList::add/T"), not under the receiver's
            // ("MyList::add/T", the resolved name). Looking only at the
            // receiver left the call without a signature: `m.add(3)` on a
            // `MyList extends ArrayList<Int>` stored a raw int and was not
            // checked. The declaring class's type parameters are bound through
            // the receiver's supertype (T -> Int), so the declared `T`
            // parameter reads as `Int`.
            std::string declaringMethodName = resolvedMethodName;
            std::shared_ptr<runtimeTypes::klass::MethodDefinition> inheritedMethod;
            {
                const std::string receiverType = ::types::TypeConversionUtils::stripNullable(objectClassName);
                auto receiverClass = receiverType.empty() ? nullptr
                    : ctx.env->findClass(::types::TypeConversionUtils::extractBaseTypeName(receiverType));
                if (receiverClass)
                {
                    const auto declared =
                        receiverClass->findInstanceMethodForCallNameCached(resolvedMethodName, arguments.size());
                    if (declared.method && declared.definingClassName != receiverClass->getName())
                    {
                        inheritedMethod = declared.method;
                        declaringMethodName = declared.qualifiedName;
                        if (auto ownerBindings = types::SupertypeProjector(*ctx.env).ownerBindings(
                                receiverType, declared.definingClassName))
                        {
                            // Only the declaring class's: a type parameter of
                            // the receiver's class may have the same name.
                            genericBindings = std::move(*ownerBindings);
                        }
                    }
                }
            }

            // Push generic type bindings onto the stack for resolution during validation
            if (!genericBindings.empty())
            {
                ctx.pushGenericTypeBindings(genericBindings);
            }

            // Setup method-level generic type bindings if method has type arguments
            bool hasMethodGenericBindings = false;
            std::unordered_map<std::string, std::string> methodGenericBindings;

            // Extract base class name (without nullable suffix or generic parameters) for method lookup
            std::string baseClassName = ::types::TypeConversionUtils::stripNullable(objectClassName);
            size_t anglePos = baseClassName.find('<');
            if (anglePos != std::string::npos)
            {
                baseClassName = baseClassName.substr(0, anglePos);
            }

            // Build qualified method name for metadata lookup
            std::string qualifiedMethodName = baseClassName.empty() ? methodName : (baseClassName + "::" + methodName);
            // MYT-614: an interface receiver resolves to the bare method name,
            // and the program holds only top-level and native functions
            // under a bare name (`indexOf`, `hashCode`, a script's own `add`):
            // never the callee. Taking one for the callee left the argument
            // of List<Int>.indexOf(3) unboxed and checked `xs.add(3)` against
            // a top-level `add`.
            const bool interfaceReceiver = isInterfaceReceiver(ctx, baseClassName);
            // MYT-620: the same holds for any receiver that is not a class (one
            // typed by a type parameter, or of unknown type): its call keeps
            // the bare name too. A top-level `add(int, int, int)` made
            // `x.add(3)` on a `T x` fail with "expects 2 parameter(s)".
            const bool classQualified = declaringMethodName.find("::") != std::string::npos;
            const auto* methodMetadata =
                (interfaceReceiver || !classQualified) ? nullptr : ctx.program.getFunction(declaringMethodName);

            // Fallback to class definition if bytecode metadata not available
            std::shared_ptr<runtimeTypes::klass::MethodDefinition> methodDef;
            if (!methodMetadata && inheritedMethod)
            {
                methodDef = inheritedMethod;  // MYT-620: declared by an ancestor
            }
            else if (!methodMetadata && !baseClassName.empty())
            {
                auto classDef = ctx.env->findClass(baseClassName);
                if (classDef)
                {
                    auto overloads = classDef->getAllInstanceMethodOverloads(methodName);
                    if (overloads.size() == 1)
                    {
                        methodDef = overloads[0];
                    }
                    else if (overloads.size() > 1)
                    {
                        size_t argCount = arguments.size();
                        for (const auto& overload : overloads)
                        {
                            // Instance methods have 'this' as first param, so compare argCount+1
                            if (overload->getParameters().size() == argCount + 1)
                            {
                                methodDef = overload;
                                break;
                            }
                        }
                        if (!methodDef && !overloads.empty())
                        {
                            methodDef = overloads[0];
                        }
                    }
                }
            }

            if (node->hasGenericTypeArguments())
            {
                const auto& methodTypeArgs = node->getGenericTypeArguments();

                // MYT-597: an interface receiver's method is the interface
                // signature (its own or an inherited one). It had neither
                // metadata nor a class definition, so explicit type arguments
                // were not counted and never bound for the callee
                // ("Type parameter 'R' is not bound in this context").
                const std::optional<std::vector<std::string>> interfaceTypeParams = interfaceReceiver
                    ? ctx.typeInference.interfaceMethodTypeParameters(objectClassName, methodName, arguments.size())
                    : std::nullopt;
                const bool calleeKnown = methodMetadata || methodDef || interfaceTypeParams;

                // PHASE 4: Validate that method is generic
                bool isGenericMethod = false;
                size_t expectedTypeParamCount = 0;

                if (methodMetadata)
                {
                    isGenericMethod = !methodMetadata->genericTypeParameters.empty();
                    expectedTypeParamCount = methodMetadata->genericTypeParameters.size();
                }
                else if (methodDef)
                {
                    isGenericMethod = !methodDef->getGenericTypeParameters().empty();
                    expectedTypeParamCount = methodDef->getGenericTypeParameters().size();
                }
                else if (interfaceTypeParams)
                {
                    isGenericMethod = !interfaceTypeParams->empty();
                    expectedTypeParamCount = interfaceTypeParams->size();
                }

                // Skip validation if we couldn't determine method info (e.g., chained calls in Phase 1)
                if (!isGenericMethod && calleeKnown)
                {
                    throw errors::TypeException(
                        "Method '" + qualifiedMethodName + "' is not generic but used with type arguments",
                        node->getLocation()
                    );
                }

                if (calleeKnown && methodTypeArgs.size() != expectedTypeParamCount)
                {
                    throw errors::TypeException(
                        "Method '" + methodName + "' expects " +
                        std::to_string(expectedTypeParamCount) +
                        " type argument(s), but got " +
                        std::to_string(methodTypeArgs.size()),
                        node->getLocation()
                    );
                }

                for (const auto& typeArg : methodTypeArgs)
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

                std::vector<std::string> methodGenericParams;
                if (methodMetadata)
                {
                    methodGenericParams = methodMetadata->genericTypeParameters;
                }
                else if (methodDef)
                {
                    for (const auto& param : methodDef->getGenericTypeParameters())
                    {
                        methodGenericParams.push_back(param.name);
                    }
                }
                else if (interfaceTypeParams)
                {
                    methodGenericParams = *interfaceTypeParams;
                }

                for (size_t i = 0; i < methodGenericParams.size() && i < methodTypeArgs.size(); ++i)
                {
                    methodGenericBindings[methodGenericParams[i]] = methodTypeArgs[i];
                }

                if (!methodGenericBindings.empty())
                {
                    // MYT-603: CompilerContext::resolveGenericType reads only
                    // the top map, so the method's map also carries the
                    // receiver's bindings ({U: Tag} + {T: Num}). Otherwise the
                    // receiver's T stays unsubstituted in expected parameter
                    // types. A method type parameter cannot shadow a class one
                    // (MethodCompilerHelper rejects it), so the merge is
                    // unambiguous. BIND_TYPE_ARGS still stages only the
                    // method's own bindings.
                    auto visibleBindings = genericBindings;
                    for (const auto& [param, arg] : methodGenericBindings)
                    {
                        visibleBindings[param] = arg;
                    }
                    ctx.pushGenericTypeBindings(visibleBindings);
                    hasMethodGenericBindings = true;
                }
            }
            else
            {
                // PHASE 1: Require explicit type arguments for generic methods
                bool requiresTypeArgs = false;
                if (methodMetadata && !methodMetadata->genericTypeParameters.empty())
                {
                    requiresTypeArgs = true;
                }
                else if (methodDef && !methodDef->getGenericTypeParameters().empty())
                {
                    requiresTypeArgs = true;
                }

                if (requiresTypeArgs)
                {
                    throw errors::TypeException(
                        "Generic method '" + methodName + "' requires explicit type arguments. " +
                        "Phase 1 does not support type inference for method calls.",
                        node->getLocation()
                    );
                }
            }

            // Validate instance method exists at compile time
            validateReceiverMethodExists(objectClassName, methodName, arguments.size(), node->getLocation());

            // Validate parameter count and types for instance methods
            if (!objectClassName.empty())
            {
                if (!interfaceReceiver && classQualified)
                {
                    paramValidator->validateMethodParameters(methodName, declaringMethodName, arguments, node->getLocation());
                }
                // MYT-611: an interface receiver is checked against its signature.
                paramValidator->validateInterfaceMethodParameters(methodName, objectClassName, arguments,
                                                                  node->getLocation());
            }

            // MYT-659: lib/reflect's one-line wrappers (Method.invoke, ...)
            // compile to their native, the receiver as its first argument.
            const auto* forwarder = interfaceReceiver ? nullptr
                : types::ReflectForwarderIntrinsic::match(*ctx.env, baseClassName, methodName, resolvedMethodName,
                                                          arguments.size(), node->hasGenericTypeArguments());

            // First, compile the object expression
            bool nonNullReceiver = isReceiverNonNullable(node->getObject());
            bool safe = node->getIsSafe();

            // Safe navigation (obj?.method()) permits a nullable receiver and
            // short-circuits to null; only a plain '.' on a nullable receiver
            // is a hard error.
            if (!nonNullReceiver && !safe)
            {
                throw errors::TypeException(
                    "Cannot call method '" + methodName + "' on nullable receiver. "
                    "Add a null check (if (x != null) { ... }) or change the receiver's declared type to non-nullable.",
                    node->getLocation()
                );
            }

            // MYT-602: the expected type of the whole expression is not the
            // receiver's (`Stream<String> s = Streams::of(ints).map(...)`);
            // hide it so return-context inference doesn't see it.
            if (!receiverOnStack)
            {
                ctx.pushExpectedTypeContext(types::ExpectedTypeContext::none());
                node->getObject()->accept(ctx.visitor);
                ctx.popExpectedTypeContext();
            }

            // MYT-374: desugar obj?.method() to a DUP + JUMP_IF_NULL short-circuit.
            // On a null receiver: pop it and push null; otherwise compile args and
            // CALL_METHOD as normal with a provably non-null receiver.
            size_t safeJumpNull = 0;
            if (safe)
            {
                ctx.emitter.emitWithLocation(bytecode::OpCode::DUP, node);
                safeJumpNull = ctx.emitter.emitJump(bytecode::OpCode::JUMP_IF_NULL, node);
            }

            // An interface receiver takes its expected parameter types from the
            // interface that declares the method: the receiver's own, or
            // (MYT-614) one it extends. `add` of List<Int> is declared on
            // Collection, so its int argument was passed unboxed.
            std::vector<std::string> interfaceParameterTypes;
            if (interfaceReceiver)
            {
                if (auto expectedTypes = ctx.typeInference.interfaceMethodExpectedParameterTypes(
                        objectClassName, methodName, arguments.size()))
                {
                    interfaceParameterTypes = std::move(*expectedTypes);
                }
            }

            for (size_t i = 0; i < arguments.size(); ++i)
            {
                bool autoBoxed = false;

                std::string expectedType;
                bool hasExpectedType = false;

                if (methodMetadata && !methodMetadata->parameterTypes.empty())
                {
                    // For instance methods, parameterTypes[0] is 'this', so offset by 1
                    size_t paramIndex = i + 1;

                    if (paramIndex < methodMetadata->parameterTypes.size())
                    {
                        expectedType = methodMetadata->parameterTypes[paramIndex];
                        hasExpectedType = true;
                    }
                }
                else if (methodDef && !methodDef->getUnifiedParameters().empty())
                {
                    const auto& uParams = methodDef->getUnifiedParameters();
                    // unifiedParameters already exclude 'this' for instance methods
                    if (i < uParams.size())
                    {
                        expectedType = uParams[i].second ? uParams[i].second->toString() : "void";
                        hasExpectedType = true;
                    }
                }
                else if (i < interfaceParameterTypes.size() && !interfaceParameterTypes[i].empty())
                {
                    expectedType = interfaceParameterTypes[i];
                    hasExpectedType = true;
                }

                if (hasExpectedType)
                {
                    // Method- and class-level bindings are both in the top
                    // map (MYT-603); nested parameters resolve too, e.g.
                    // Predicate<T> on Stream<Int> -> Predicate<Int>.
                    // Without the `?` of a `Holder<Int?>`: its `T` takes a boxed
                    // int like `Int` does (MYT-727).
                    expectedType = ::types::TypeConversionUtils::stripNullable(ctx.resolveGenericType(expectedType));

                    value::ValueType argType = ctx.typeInference.inferExpressionType(arguments[i].get());

                    bool needsBoxing = false;
                    std::string boxClassName;

                    if (expectedType == "Int" && argType == value::ValueType::INT)
                    {
                        needsBoxing = true;
                        boxClassName = "Int";
                    }
                    else if (expectedType == "Float" && argType == value::ValueType::FLOAT)
                    {
                        needsBoxing = true;
                        boxClassName = "Float";
                    }
                    else if (expectedType == "Bool" && argType == value::ValueType::BOOL)
                    {
                        needsBoxing = true;
                        boxClassName = "Bool";
                    }
                    else if (expectedType == "String" && argType == value::ValueType::STRING)
                    {
                        needsBoxing = true;
                        boxClassName = "String";
                    }

                    if (needsBoxing)
                    {
                        arguments[i]->accept(ctx.visitor);
                        size_t classNameIndex = ctx.program.getConstantPool().addString(boxClassName);
                        auto boxClassDef = ctx.env->findClass(boxClassName);
                        bool boxIsValue = boxClassDef && boxClassDef->isValueClass();
                        if (boxIsValue) {
                            ctx.emitter.emitWithLocation(bytecode::OpCode::NEW_VALUE_OBJECT,
                                                        static_cast<uint64_t>(classNameIndex),
                                                        1u, arguments[i].get());
                            ctx.emitter.emitWithLocation(bytecode::OpCode::OBJECT_TO_VALUE, arguments[i].get());
                        } else {
                            ctx.emitter.emitWithLocation(bytecode::OpCode::NEW_OBJECT,
                                                        static_cast<uint64_t>(classNameIndex),
                                                        1u, arguments[i].get());
                        }
                        autoBoxed = true;
                    }
                }

                if (!autoBoxed)
                {
                    {
                        ExpectedTypeScope scope(ctx, ExpectedTypeScope::forArgument(
                            arguments[i].get(), hasExpectedType ? expectedType : ""));
                        arguments[i]->accept(ctx.visitor);
                    }
                    // MYT-649: a box argument to a primitive parameter arrives unboxed.
                    if (hasExpectedType)
                    {
                        BoxUnboxing::unboxTo(ctx, expectedType, arguments[i].get());
                    }
                    // MYT-606: an int argument to a float parameter is a float.
                    if (hasExpectedType && !baseClassName.empty() && !(methodMetadata && methodMetadata->isNative))
                    {
                        NumericWidening::widenTo(ctx, expectedType, arguments[i].get());
                    }
                }
            }

            // Pop generic type bindings after argument compilation (method-level first, then class-level)
            if (hasMethodGenericBindings)
            {
                ctx.popGenericTypeBindings();
            }
            if (!genericBindings.empty())
            {
                ctx.popGenericTypeBindings();
            }

            // MYT-228: stage method-level type-arg bindings into the next frame.
            // Class-level bindings (on the receiver via ObjectInstance::genericTypeBindings)
            // don't need forwarding — resolveTypeParameter walks them via getThisInstanceRaw.
            // Skip BIND_TYPE_ARGS for primitive-optimized opcodes — those don't push a
            // CallFrame so there'd be nothing to consume the staged bindings.
            bool isPrimitiveOptimized =
                vm::compiler::PrimitiveMethodOptimizer::canOptimizeMethod(baseClassName, methodName, arguments.size());
            if (!isPrimitiveOptimized && !methodGenericBindings.empty())
            {
                // MYT-630: staged by position ("#0", "#1", ...), not under the
                // names of the method the compiler resolved: the method that
                // runs is chosen at run time and may name its type parameters
                // differently (an interface's `<T> isA` implemented as
                // `<A> isA`, a base method overridden with other names). The
                // callee's frame renames them (utils::bindPositionalTypeArgs).
                const auto& explicitTypeArgs = node->getGenericTypeArguments();
                std::unordered_map<std::string, std::string> positional;
                for (size_t i = 0; i < methodGenericBindings.size() && i < explicitTypeArgs.size(); ++i)
                {
                    positional["#" + std::to_string(i)] = explicitTypeArgs[i];
                }
                emitBindTypeArgsForMethodCall(node, positional);
            }

            // PHASE 3 OPTIMIZATION: optimizable primitive method call?
            bytecode::OpCode opcodeToEmit = bytecode::OpCode::CALL_METHOD;

            if (isPrimitiveOptimized) {
                opcodeToEmit = vm::compiler::PrimitiveMethodOptimizer::getOptimizedOpCode(baseClassName, methodName);
                ctx.emitter.emitWithLocation(opcodeToEmit, node);
            } else if (forwarder) {
                // [receiver, args...] is already the native's argument list.
                // CALL always pushes the native's result, as CALL_METHOD
                // pushes a method's (a void one's null), so a statement's POP
                // stays balanced.
                size_t nativeNameIndex = ctx.program.getConstantPool().addString(forwarder->native);
                ctx.emitter.emitWithLocation(bytecode::OpCode::CALL,
                                 static_cast<uint64_t>(nativeNameIndex),
                                 static_cast<uint64_t>(arguments.size() + 1), node);
            } else {
                size_t methodNameIndex = ctx.program.getConstantPool().addString(resolvedMethodName);
                ctx.emitter.emitWithLocation(bytecode::OpCode::CALL_METHOD,
                                 static_cast<uint64_t>(methodNameIndex),
                                 static_cast<uint64_t>(arguments.size()), node);
                ctx.program.setLastInstructionFlags(bytecode::BytecodeProgram::INSTR_FLAG_NONNULL_RECEIVER);
            }

            // MYT-374: close the safe-navigation short-circuit.
            if (safe)
            {
                size_t safeEndJump = ctx.emitter.emitJump(bytecode::OpCode::JUMP, node);
                ctx.emitter.patchJump(safeJumpNull);
                ctx.emitter.emitWithLocation(bytecode::OpCode::POP, node);
                ctx.emitter.emitWithLocation(bytecode::OpCode::PUSH_NULL, node);
                ctx.emitter.patchJump(safeEndJump);
            }
        }
    }
}
