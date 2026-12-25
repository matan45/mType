#include "FunctionCallHelper.hpp"
#include "BoxUnboxing.hpp"
#include "ElementRead.hpp"
#include "ExpectedTypeScope.hpp"
#include "ImplicitReceiverCall.hpp"
#include "NumericWidening.hpp"
#include "TypedArgumentCompiler.hpp"
#include <cstddef>
#include <cstdint>
#include "../validation/CompileTimeValidator.hpp"
#include "../../../environment/registry/SignatureUtils.hpp"
#include "../../../ast/nodes/classes/MethodNode.hpp"
#include "../../../types/TypeConversionUtils.hpp"
#include "../../bytecode/OpCode.hpp"

namespace vm::compiler::visitors
{
    void FunctionCallHelper::emitStaticMethodCall(ast::FunctionCallNode* node, const std::string& functionName,
                                                  const std::vector<std::unique_ptr<ast::ASTNode>>& arguments)
    {
        std::string actualFunctionName = functionName;

        // Replace "this::" with the actual class name when inside a class.
        if (actualFunctionName.substr(0, 6) == "this::" && ctx.currentClassNode)
        {
            std::string methodName = actualFunctionName.substr(6);
            actualFunctionName = ctx.currentClassNode->getClassName() + "::" + methodName;
        }

        std::string className;
        std::string methodName;
        // MYT-610: split at the LAST `::`, like the generic form and static
        // fields (`A::B::m` is `m` on `A::B`).
        size_t colonPos = actualFunctionName.rfind("::");
        if (colonPos != std::string::npos)
        {
            className = actualFunctionName.substr(0, colonPos);
            methodName = actualFunctionName.substr(colonPos + 2);
        }

        if (ctx.compileTimeValidator && !className.empty())
        {
            ctx.compileTimeValidator->validateStaticMethodExists(className, methodName,
                                                                 arguments.size(), node->getLocation());
        }

        std::string resolvedMethodName = actualFunctionName;
        if (!className.empty())
        {
            resolvedMethodName = overloadResolver->resolveStaticMethodOverload(
                className, methodName, arguments, node->getLocation(), node->getGenericTypeArguments());
        }

        // MYT-610: compiled against the resolved overload's parameters, so an
        // int argument to a float parameter is widened (INT_TO_FLOAT) as on
        // every other call path; it used to be compiled untyped.
        TypedArgumentCompiler::compile(ctx, arguments,
                                       staticCallParameterTypes(className, methodName, resolvedMethodName,
                                                                arguments.size()));

        emitBindTypeArgsIfNeeded(node);

        // MYT-197: bake the $static suffix at compile time so the runtime
        // CALL_STATIC handler doesn't rebuild the string on every call.
        // resolveStaticMethodOverload appends $static on the happy path;
        // ensureStaticSuffix covers the className-empty fallback above.
        runtimeTypes::klass::SignatureUtils::ensureStaticSuffix(resolvedMethodName);
        size_t nameIndex = ctx.program.getConstantPool().addString(resolvedMethodName);
        ctx.emitter.emitWithLocation(bytecode::OpCode::CALL_STATIC,
                                     static_cast<uint64_t>(nameIndex),
                                     static_cast<uint64_t>(arguments.size()), node);
    }

    std::vector<std::string> FunctionCallHelper::staticCallParameterTypes(const std::string& className,
                                                                          const std::string& methodName,
                                                                          const std::string& resolvedMethodName,
                                                                          size_t argCount) const
    {
        if (const auto* metadata = ctx.program.getFunction(resolvedMethodName))
        {
            return metadata->parameterTypes;
        }
        // The overload of a class loaded from a library, which has no metadata.
        if (const auto* signature = ctx.typeInference.classMethodSignature(resolvedMethodName, argCount);
            signature && signature->isStatic)
        {
            return signature->parameterTypes;
        }
        // The class being compiled has no metadata for a method whose body
        // comes later; its AST has the parameters (MYT-606).
        if (ctx.currentClassNode && ctx.currentClassNode->getClassName() == className)
        {
            auto own = TypedArgumentCompiler::classNodeMethodParameters(ctx.currentClassNode, methodName,
                                                                         argCount, true);
            if (!own.empty())
            {
                return own;
            }
        }
        return TypedArgumentCompiler::methodParameters(ctx.env->findClass(className), methodName, argCount);
    }

    void FunctionCallHelper::emitOwnInstanceMethodCall(ast::FunctionCallNode* node, const std::string& functionName,
                                                       const std::vector<std::unique_ptr<ast::ASTNode>>& arguments)
    {
        const std::string& className = ctx.currentClassNode->getClassName();
        if (ctx.compileTimeValidator)
        {
            ctx.compileTimeValidator->validateInstanceMethodExists(className, functionName, arguments.size(),
                                                                   node->getLocation());
        }

        // Push 'this' before the arguments. In a lambda with parameters it is a
        // captured local, not slot 0 (MYT-718).
        const size_t thisSlot = ctx.variableTracker.resolveLocal(
            "this", ctx.functionFrameManager.currentFrame().localStartSlot);
        ctx.emitter.emitWithLocation(bytecode::OpCode::LOAD_LOCAL,
                                     static_cast<uint64_t>(thisSlot == SIZE_MAX ? 0 : thisSlot), node);
        const std::string callName = ImplicitReceiverCall::compileArguments(
            ctx, *overloadResolver, className, functionName, arguments, node->getLocation());

        size_t nameIndex = ctx.program.getConstantPool().addString(callName);
        ctx.emitter.emitWithLocation(bytecode::OpCode::CALL_METHOD,
                                     static_cast<uint64_t>(nameIndex),
                                     static_cast<uint64_t>(arguments.size()), node);
        // 'this' is always non-null.
        ctx.program.setLastInstructionFlags(bytecode::BytecodeProgram::INSTR_FLAG_NONNULL_RECEIVER);
    }

    void FunctionCallHelper::emitRegularFunctionCall(ast::FunctionCallNode* node, const std::string& resolvedFunctionName,
                                                     const std::vector<std::unique_ptr<ast::ASTNode>>& arguments)
    {
        // Extract plain function name from resolved name (e.g. "process/T" -> "process").
        std::string plainFunctionName = resolvedFunctionName;
        size_t slashPos = resolvedFunctionName.find('/');
        if (slashPos != std::string::npos)
        {
            plainFunctionName = resolvedFunctionName.substr(0, slashPos);
        }

        if (ctx.compileTimeValidator)
        {
            std::string currentClassName = ctx.currentClassNode ? ctx.currentClassNode->getClassName() : "";
            ctx.compileTimeValidator->validateFunctionExists(plainFunctionName, node->getLocation(), currentClassName);
        }

        const auto* funcMetadata = ctx.typeInference.calledFunction(resolvedFunctionName, arguments.size());
        // MYT-749: `print(a[i])` shows null; a native checks its own arguments.
        const auto natives = ctx.env->getNativeRegistry();
        const bool isNative = funcMetadata ? funcMetadata->isNative
                                           : natives && natives->hasNativeFunction(plainFunctionName);

        for (size_t i = 0; i < arguments.size(); ++i)
        {
            if (isNative)
            {
                ElementRead::setTakesNull(arguments[i].get(), true);
            }
            if (funcMetadata && i < funcMetadata->parameterTypes.size())
            {
                std::string expectedType = ctx.resolveGenericType(funcMetadata->parameterTypes[i]);
                value::ValueType expectedValueType = ::types::TypeConversionUtils::stringToValueType(expectedType);

                compileArgumentWithAutoBoxing(arguments[i].get(), expectedType, expectedValueType);
                // MYT-606: an int argument to a float parameter arrives as a
                // float (compiled callees already widened on JIT entry; the
                // interpreter did not). Natives convert their own arguments.
                if (!funcMetadata->isNative)
                {
                    NumericWidening::widenTo(ctx, expectedValueType, arguments[i].get());
                }
            }
            else
            {
                value::ValueType argType = ctx.typeInference.inferExpressionType(arguments[i].get());

                if (argType == value::ValueType::OBJECT)
                {
                    std::string argClassName = ctx.typeInference.inferExpressionClassName(arguments[i].get());

                    // Auto-unbox Box types for native functions (EXCEPT String):
                    // 1. String concatenation with mixed types may return primitive strings.
                    // 2. Native functions like print() handle both primitive and Box strings.
                    // null stays null: `print(map.get("none"))`.
                    arguments[i]->accept(ctx.visitor);
                    if ((argClassName == "Int" || argClassName == "Float" || argClassName == "Bool") &&
                        BoxUnboxing::isLoaded(ctx, argClassName))
                    {
                        BoxUnboxing::emitGetValueOrNull(ctx, arguments[i].get());
                    }
                }
                else
                {
                    arguments[i]->accept(ctx.visitor);
                }
            }
        }

        // A function imported under an alias is never the class's own static.
        const bool callsImport = node->getImportedName() != node->getFunctionName();
        bool isStaticMethodOfCurrentClass = false;
        // A free function of that name was resolved already.
        if (ctx.currentClassNode && !callsImport && resolvedFunctionName == plainFunctionName &&
            !ctx.program.getFunction(plainFunctionName))
        {
            std::string currentClassName = ctx.currentClassNode->getClassName();
            auto classRegistry = ctx.env->getClassRegistry();
            auto classDef = classRegistry->findClass(currentClassName);
            if (classDef)
            {
                const auto& staticMethods = classDef->getStaticMethods();
                if (staticMethods.find(plainFunctionName) != staticMethods.end())
                {
                    isStaticMethodOfCurrentClass = true;
                }
            }
        }

        // MYT-228: all three terminal CALL_* paths below trigger pushCallFrame
        // which consumes ExecutionContext::pendingTypeArgs.
        emitBindTypeArgsIfNeeded(node);

        if (isStaticMethodOfCurrentClass)
        {
            // MYT-197: bake $static at compile time (use plain name, not resolved).
            std::string qualifiedName = ctx.currentClassNode->getClassName() + "::" + plainFunctionName + "$static";
            size_t nameIndex = ctx.program.getConstantPool().addString(qualifiedName);
            ctx.emitter.emitWithLocation(bytecode::OpCode::CALL_STATIC,
                                         static_cast<uint64_t>(nameIndex),
                                         static_cast<uint64_t>(arguments.size()), node);
        }
        else
        {
            const auto* funcMeta = ctx.program.getFunction(resolvedFunctionName);
            size_t funcIndex = ctx.program.getFunctionIndex(resolvedFunctionName);

            if (funcMeta && !funcMeta->isNative && funcIndex != SIZE_MAX)
            {
                ctx.emitter.emitWithLocation(bytecode::OpCode::CALL_FAST,
                                             static_cast<uint64_t>(funcIndex),
                                             static_cast<uint64_t>(arguments.size()), node);
            }
            else
            {
                size_t nameIndex = ctx.program.getConstantPool().addString(resolvedFunctionName);
                ctx.emitter.emitWithLocation(bytecode::OpCode::CALL,
                                             static_cast<uint64_t>(nameIndex),
                                             static_cast<uint64_t>(arguments.size()), node);
            }
        }
    }

    void FunctionCallHelper::compileArgumentWithAutoBoxing(ast::ASTNode* argument,
                                                          const std::string& expectedTypeName,
                                                          value::ValueType expectedType)
    {
        {
            // Lambdas need the target type to infer SAM parameter types when
            // passed directly as function arguments.
            ExpectedTypeScope scope(ctx, expectedType == value::ValueType::OBJECT
                ? ExpectedTypeScope::forArgument(ctx, argument, expectedTypeName) : types::ExpectedTypeContext::none());
            argument->accept(ctx.visitor);
        }
        if (!BoxUnboxing::boxTo(ctx, expectedTypeName, argument))
        {
            BoxUnboxing::unboxTo(ctx, expectedType, argument, ctx.typeInference.inferExpressionType(argument),
                                 ctx.typeInference.inferExpressionClassName(argument));
        }
    }
}
