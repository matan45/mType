#include "MethodCompilerHelper.hpp"
#include "ConstructorAutoBind.hpp"
#include "../types/NullConditionFacts.hpp"
#include "ElementRead.hpp"
#include "ExpectedTypeScope.hpp"
#include "FieldAccessEmitter.hpp"
#include "FieldStoreCheck.hpp"
#include <cstddef>
#include <cstdint>
#include "../../bytecode/OpCode.hpp"
#include "../../../ast/nodes/classes/FieldNode.hpp"
#include "../../../ast/nodes/expressions/VariableNode.hpp"
#include "../../../types/TypeConversionUtils.hpp"
#include "../../MethodSignature.hpp"
#include "../registration/MemberLinkName.hpp"
#include "../types/DeclaredParent.hpp"
#include "TrivialConstructorMarker.hpp"

namespace vm::compiler::visitors
{
    namespace
    {
        // The implicit super() of a constructor that does not call
        // super(...): the parent's no-arg constructor, unless running it does
        // nothing (TrivialConstructorMarker::constructorIsEmpty). MYT-498:
        // finding a generic parent made `new ArrayList()` run AbstractList's
        // and AbstractCollection's empty constructors.
        void emitImplicitSuperConstructor(CompilerContext& ctx,
                                          const std::shared_ptr<runtimeTypes::klass::ClassDefinition>& parentClassDef,
                                          const std::string& className, ast::ASTNode* node)
        {
            const auto* parentDefaultCtor = parentClassDef ? parentClassDef->findConstructor(0) : nullptr;
            if (!parentDefaultCtor || TrivialConstructorMarker::constructorIsEmpty(parentDefaultCtor))
            {
                return;
            }
            size_t classNameIndex = ctx.program.getConstantPool().addString(className);
            ctx.emitter.emitWithLocation(bytecode::OpCode::SUPER_CONSTRUCTOR,
                                         static_cast<uint64_t>(classNameIndex), static_cast<uint64_t>(0), node);
            ctx.emitter.emitWithLocation(bytecode::OpCode::POP, node);  // a constructor returns `this`
        }
    }

    MethodCompilerHelper::MethodCompilerHelper(CompilerContext& context)
        : ctx(context)
    {
    }

    void MethodCompilerHelper::compileDefaultConstructor(ast::ClassNode* node)
    {
        size_t skipJump = ctx.emitter.emitJump(bytecode::OpCode::JUMP, node);
        size_t constructorStart = ctx.program.getCurrentOffset();

        std::vector<std::string> paramNames = {"this"};

        std::string className = node->getClassName();
        std::string constructorName = className + "::<init>";

        // Pre-register so exception tables can be added during initialization.
        bytecode::BytecodeProgram::FunctionMetadata tempMetadata;
        tempMetadata.name = constructorName;
        tempMetadata.startOffset = constructorStart;
        tempMetadata.instructionCount = 0;
        tempMetadata.localCount = 0;
        tempMetadata.parameterCount = 1;
        tempMetadata.returnType = "object";
        tempMetadata.isStatic = false;
        tempMetadata.isNative = false;
        ctx.program.registerFunction(constructorName, tempMetadata);

        // MYT-112: isConstructor=true allows bare `return;`.
        ctx.functionFrameManager.enterFunctionFrame(constructorName,
                                                    "object",
                                                    ctx.variableTracker.getNextLocalSlot(),
                                                    ctx.variableTracker.getCurrentScopeDepth(),
                                                    false,
                                                    false,
                                                    true);
        ctx.variableTracker.beginScope();

        ctx.variableTracker.declareLocal("this", value::ValueType::OBJECT,
                                         node->getClassName());

        ctx.functionFrameManager.updateMaxLocalSlot(ctx.variableTracker.getNextLocalSlot());

        if (node->hasParentClass())
        {
            // MYT-498: a generic parent ("Base<Tag>") is registered as Base;
            // its no-arg constructor and field initializers never ran.
            emitImplicitSuperConstructor(ctx, types::declaredParentClass(*ctx.env, *node), node->getClassName(),
                                         node);
        }

        initializeInstanceFields(node);

        ctx.emitter.emitWithLocation(bytecode::OpCode::LOAD_LOCAL, 0u, node);
        ctx.emitter.emitWithLocation(bytecode::OpCode::RETURN_VALUE, node);

        size_t localCount = ctx.functionFrameManager.getLocalCount();

        const auto& locals = ctx.variableTracker.getLocals();
        const auto& currentFrame = ctx.functionFrameManager.currentFrame();
        std::vector<std::string> localVarNames(localCount);
        for (const auto& local : locals)
        {
            if (local.slot >= currentFrame.localStartSlot)
            {
                size_t relativeSlot = local.slot - currentFrame.localStartSlot;
                if (relativeSlot < localCount)
                {
                    localVarNames[relativeSlot] = local.name;
                }
            }
        }

        ctx.variableTracker.endScope();
        ctx.functionFrameManager.exitFunctionFrame();

        size_t constructorEnd = ctx.program.getCurrentOffset();
        ctx.emitter.patchJump(skipJump);

        // Preserve exception table built during initialization.
        auto* existingMetadata = const_cast<bytecode::BytecodeProgram::FunctionMetadata*>(
            ctx.program.getFunction(constructorName)
        );

        bytecode::BytecodeProgram::FunctionMetadata metadata;
        metadata.name = constructorName;
        metadata.startOffset = constructorStart;
        metadata.instructionCount = constructorEnd - constructorStart;
        metadata.localCount = localCount;
        metadata.parameterCount = 1;
        metadata.parameterNames = paramNames;
        metadata.returnType = "object";
        metadata.isStatic = false;
        metadata.isNative = false;
        metadata.localVariableNames = localVarNames;

        if (existingMetadata) {
            metadata.exceptionTable = existingMetadata->exceptionTable;
        }

        ctx.program.registerFunction(metadata.name, metadata);

        if (node->isGeneric())
        {
            std::string fullClassName = node->getFullClassName();
            std::string genericConstructorName = fullClassName + "::<init>";
            metadata.name = genericConstructorName;
            ctx.program.registerFunction(genericConstructorName, metadata);
        }
    }

    void MethodCompilerHelper::initializeInstanceFields(ast::ClassNode* node)
    {
        // MYT-212: emit class-targeted SET_FIELD_TYPED so the inline
        // initializer writes to THIS class's own slot, not the most-derived
        // slot of the runtime instance. Without this, when Child shadows
        // Parent's `x`, Parent's initializer (running during construction of
        // a Child instance) would land in Child's slot, leaving Parent's
        // slot uninitialised — and `super.x` would read 0.
        const std::string& enclosingClassName = node->getClassName();
        size_t classNameIndex = ctx.program.getConstantPool().addString(enclosingClassName);

        auto& fields = node->getFields();
        for (const auto& fieldPtr : fields)
        {
            if (auto* fieldNode = dynamic_cast<ast::FieldNode*>(fieldPtr.get()))
            {
                if (!fieldNode->getIsStatic() && fieldNode->getInitialValue())
                {
                    ctx.emitter.emitWithLocation(bytecode::OpCode::LOAD_LOCAL, 0u, fieldNode);

                    FieldStoreCheck storeCheck(ctx);
                    ElementRead::setTakesNull(fieldNode->getInitialValue(),
                                              storeCheck.takesNull(enclosingClassName, fieldNode->getName()));
                    {
                        // MYT-606: a literal initializer takes the field's type.
                        ExpectedTypeScope scope(ctx, storeCheck.literalContext(
                            enclosingClassName, fieldNode->getName(), fieldNode->getInitialValue()));
                        fieldNode->getInitialValue()->accept(ctx.visitor);
                    }
                    storeCheck.checkStore(enclosingClassName, fieldNode->getName(),
                                          fieldNode->getInitialValue(), fieldNode->getLocation());

                    std::string fieldName = fieldNode->getName();
                    size_t fieldNameIndex = ctx.program.getConstantPool().addString(fieldName);
                    ctx.emitter.emitWithLocation(bytecode::OpCode::SET_FIELD_TYPED,
                        std::vector<uint64_t>{
                            static_cast<uint64_t>(classNameIndex),
                            static_cast<uint64_t>(fieldNameIndex)
                        }, fieldNode);

                    // SET_FIELD_TYPED leaves the assigned value on the stack
                    // (mirroring SET_FIELD for chained-assignment expressions);
                    // pop it so the ctor body sees a clean stack.
                    ctx.emitter.emitWithLocation(bytecode::OpCode::POP, fieldNode);
                }
            }
        }
    }

    value::Value MethodCompilerHelper::compileMethod(ast::MethodNode* node)
    {
        bool isStatic = node->getIsStatic();

        bool wasInInstanceMethod = ctx.inInstanceMethod;
        bool wasInStaticMethod = ctx.inStaticMethod;
        ast::MethodNode* wasMethodNode = ctx.currentMethodNode;
        ctx.inInstanceMethod = !isStatic;
        ctx.inStaticMethod = isStatic;
        ctx.currentMethodNode = node;

        ctx.typeInference.setCurrentClassContext(ctx.currentClassNode, ctx.inInstanceMethod, ctx.inStaticMethod);

        if (node->isGeneric())
        {
            const auto& genericParams = node->getGenericTypeParameters();

            // Method-level generic parameters must not shadow class-level ones.
            if (ctx.currentClassNode && ctx.currentClassNode->isGeneric())
            {
                const auto& classGenericParams = ctx.currentClassNode->getGenericParameters();
                for (const auto& methodParam : genericParams)
                {
                    for (const auto& classParam : classGenericParams)
                    {
                        if (methodParam.name == classParam.name)
                        {
                            throw errors::TypeException(
                                "Method generic type parameter '" + methodParam.name +
                                "' shadows class-level type parameter with the same name. " +
                                "Use a different name to avoid confusion.",
                                methodParam.location
                            );
                        }
                    }
                }
            }

            for (const auto& param : genericParams)
            {
                ctx.program.getConstantPool().addString(param.name);
            }
        }

        size_t skipJump = ctx.emitter.emitJump(bytecode::OpCode::JUMP, node);
        size_t methodStart = ctx.program.getCurrentOffset();

        // MYT-161: PROFILE_ENTER as method's first instruction, mirroring
        // FunctionCompiler.cpp for standalone functions. Without this, methods
        // are never profiled hot, jitCompiler->compile is never invoked,
        // jitCodeCache stays empty, and CALL_METHOD's IC direct-JIT dispatch
        // can never fire. JIT treats PROFILE_ENTER as a no-op so it's free.
        ctx.program.emit(bytecode::OpCode::PROFILE_ENTER);

        MethodParameters params = collectMethodParameters(node, isStatic);

        // Pre-register so exception tables can be added during body compilation.
        // MYT-279 / MYT-545: the link name matches finalizeMethodCompilation's
        // overwrite, ClassRegistrar's pre-registration and the class metadata.
        std::string qualifiedMethodName = ctx.currentClassNode
            ? registration::MemberLinkName::method(*node, ctx.currentClassNode->getClassName())
            : node->getName();

        bytecode::BytecodeProgram::FunctionMetadata tempMetadata;
        tempMetadata.name = qualifiedMethodName;
        tempMetadata.startOffset = methodStart;
        tempMetadata.instructionCount = 0;
        tempMetadata.localCount = 0;
        tempMetadata.parameterCount = params.paramNames.size();
        tempMetadata.parameterNames = params.paramNames;
        tempMetadata.parameterTypes = params.paramTypes;
        tempMetadata.parameterNullable = params.paramNullable;
        tempMetadata.returnType = params.returnTypeStr;
        tempMetadata.isAsync = node->getIsAsync();
        tempMetadata.isStatic = isStatic;
        tempMetadata.isNative = false;

        ctx.program.registerFunction(qualifiedMethodName, tempMetadata);

        MethodBodyInfo bodyInfo = compileMethodBodyWithFrame(node, params, isStatic, qualifiedMethodName);

        ctx.inInstanceMethod = wasInInstanceMethod;
        ctx.inStaticMethod = wasInStaticMethod;
        ctx.currentMethodNode = wasMethodNode;

        ctx.typeInference.setCurrentClassContext(ctx.currentClassNode, ctx.inInstanceMethod, ctx.inStaticMethod);

        finalizeMethodCompilation(node, params, methodStart, skipJump, bodyInfo, isStatic);

        return std::monostate{};
    }

    value::Value MethodCompilerHelper::compileConstructor(ast::ConstructorNode* node)
    {
        const auto& params = node->getParametersWithTypes();

        bool wasInInstanceMethod = ctx.inInstanceMethod;
        ctx.inInstanceMethod = true;

        ctx.typeInference.setCurrentClassContext(ctx.currentClassNode, ctx.inInstanceMethod, ctx.inStaticMethod);

        size_t skipJump = ctx.emitter.emitJump(bytecode::OpCode::JUMP, node);

        size_t constructorStart = ctx.program.getCurrentOffset();

        std::vector<std::string> paramNames;
        paramNames.push_back("this");
        for (const auto& param : params)
        {
            paramNames.push_back(param.first);
        }

        std::string returnTypeStr = ::types::TypeConversionUtils::getTypeDisplayName(value::ValueType::OBJECT);

        std::string className = ctx.currentClassNode ? ctx.currentClassNode->getClassName() : "";

        // MYT-282 / MYT-545: one link name for the function table and metadata.
        const std::string constructorName = registration::MemberLinkName::constructor(params, className);

        bytecode::BytecodeProgram::FunctionMetadata tempMetadata;
        tempMetadata.name = constructorName;
        tempMetadata.startOffset = constructorStart;
        tempMetadata.instructionCount = 0;
        tempMetadata.localCount = 0;
        tempMetadata.parameterCount = paramNames.size();
        tempMetadata.parameterNames = paramNames;
        tempMetadata.returnType = returnTypeStr;
        tempMetadata.isStatic = false;
        tempMetadata.isNative = false;
        ctx.program.registerFunction(constructorName, tempMetadata);

        // MYT-112: isConstructor=true allows bare `return;` inside the body.
        ctx.functionFrameManager.enterFunctionFrame(constructorName,
                                                    returnTypeStr,
                                                    ctx.variableTracker.getNextLocalSlot(),
                                                    ctx.variableTracker.getCurrentScopeDepth(),
                                                    false,
                                                    false,
                                                    true);
        ctx.variableTracker.beginScope();

        // MYT-604: `this` and the parameters are typed, as in methods and free
        // functions (same declaration as FunctionCompiler), so constructor
        // bodies get the same assignment, null-safety and operator checks.
        // They used to be declared VOID with no class, which skipped them.
        ctx.variableTracker.declareLocal("this", value::ValueType::OBJECT, className);
        for (const auto& param : params)
        {
            ctx.variableTracker.declareLocal(param.first, param.second.basicType,
                                             param.second.className.value_or(""),
                                             param.second.nullable);
        }

        ctx.functionFrameManager.updateMaxLocalSlot(ctx.variableTracker.getNextLocalSlot());

        // Assign constructor parameters to matching instance fields BEFORE
        // super() so polymorphic methods called in parent constructors see
        // correct field values. Final fields are skipped — they must be
        // assigned exactly once, either via inline initializer or explicit
        // `this.X = ...`; auto-binding them would be the *first* write,
        // tripping the instance-final check on the user's explicit assignment.
        if (ctx.currentClassNode)
        {
            // MYT-610: the same list the trivial-constructor fast path copies.
            for (const auto& bound : ConstructorAutoBind::boundFields(*ctx.currentClassNode, params))
            {
                // MYT-604: the auto-bound value must fit the field. It is
                // stored before super() runs, so a parent constructor can
                // observe it even when the body later overwrites the field.
                ast::nodes::expressions::VariableNode paramRef(bound.fieldName, node->getLocation());
                FieldStoreCheck storeCheck(ctx);
                storeCheck.validateStore(className, bound.fieldName, &paramRef, node->getLocation());

                ctx.emitter.emitWithLocation(bytecode::OpCode::LOAD_LOCAL, 0u, node);
                ctx.emitter.emitWithLocation(bytecode::OpCode::LOAD_LOCAL,
                                             static_cast<uint64_t>(bound.parameterIndex + 1), node);
                storeCheck.emitConversion(className, bound.fieldName, &paramRef);

                FieldAccessEmitter(ctx).emit(bytecode::OpCode::SET_FIELD, bound.fieldName, className, node);
                ctx.emitter.emitWithLocation(bytecode::OpCode::POP, node);
            }
        }

        // The constructor that `this(...)` calls does both; here they would run twice.
        if (ctx.currentClassNode && !node->startsWithThisCall())
        {
            if (auto* superInitializer = node->getSuperInitializer();
                superInitializer && ctx.currentClassNode->hasParentClass())
            {
                superInitializer->accept(ctx.visitor);
            }
            else
            {
                // MYT-498: as in compileDefaultConstructor, a generic parent is
                // found by its base name.
                emitImplicitSuperConstructor(ctx, types::declaredParentClass(*ctx.env, *ctx.currentClassNode),
                                             ctx.currentClassNode->getClassName(), node);
            }
            initializeInstanceFields(ctx.currentClassNode);
        }

        auto* body = node->getBodyPtr();
        if (body)
        {
            // MYT-608: no null fact from outside holds in the body.
            types::NullNarrowingBarrier outerFacts(ctx.nullNarrowing, types::NullNarrowingTracker::Barrier::All);
            EnclosingBodyScope bodyScope(ctx, body);
            body->accept(ctx.visitor);
        }

        ctx.inInstanceMethod = wasInInstanceMethod;

        ctx.typeInference.setCurrentClassContext(ctx.currentClassNode, ctx.inInstanceMethod, ctx.inStaticMethod);

        // Constructors implicitly return 'this'.
        ctx.emitter.emitWithLocation(bytecode::OpCode::LOAD_LOCAL, 0u, node);
        ctx.emitter.emitWithLocation(bytecode::OpCode::RETURN_VALUE, node);

        size_t localCount = ctx.functionFrameManager.getLocalCount();

        const auto& locals = ctx.variableTracker.getLocals();
        const auto& currentFrame = ctx.functionFrameManager.currentFrame();
        std::vector<std::string> localVarNames(localCount);
        for (const auto& local : locals)
        {
            if (local.slot >= currentFrame.localStartSlot)
            {
                size_t relativeSlot = local.slot - currentFrame.localStartSlot;
                if (relativeSlot < localCount)
                {
                    localVarNames[relativeSlot] = local.name;
                }
            }
        }

        ctx.variableTracker.endScope();
        ctx.functionFrameManager.exitFunctionFrame();

        size_t constructorEnd = ctx.program.getCurrentOffset();

        ctx.emitter.patchJump(skipJump);

        // Preserve exception table built during body compilation.
        auto* existingMetadata = const_cast<bytecode::BytecodeProgram::FunctionMetadata*>(
            ctx.program.getFunction(constructorName)
        );

        bytecode::BytecodeProgram::FunctionMetadata metadata;
        metadata.name = constructorName;
        metadata.startOffset = constructorStart;
        metadata.instructionCount = constructorEnd - constructorStart;
        metadata.localCount = localCount;
        metadata.parameterCount = paramNames.size();
        metadata.parameterNames = paramNames;
        metadata.returnType = returnTypeStr;
        metadata.isStatic = false;
        metadata.localVariableNames = localVarNames;
        metadata.isNative = false;

        if (existingMetadata) {
            metadata.exceptionTable = existingMetadata->exceptionTable;
        }

        ctx.program.registerFunction(constructorName, metadata);

        if (ctx.currentClassNode && ctx.currentClassNode->isGeneric())
        {
            std::string fullClassName = ctx.currentClassNode->getFullClassName();
            std::string genericConstructorName =
                fullClassName + "::<init>/" + registration::MemberLinkName::constructorSignature(params);
            ctx.program.registerFunction(genericConstructorName, metadata);
        }

        return std::monostate{};
    }
}
