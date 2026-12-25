#include "ClassCompiler.hpp"
#include "FieldExistenceCheck.hpp"
#include "FieldStoreCheck.hpp"
#include "ImplicitReceiverCall.hpp"
#include "../overload/ConstructorSelector.hpp"
#include "../registration/MemberLinkName.hpp"
#include "../types/ObjectMethodFallback.hpp"
#include "../types/DeclaredParent.hpp"
#include "../types/NullFactKey.hpp"
#include "../types/SupertypeProjector.hpp"
#include "../validation/CompileTimeValidator.hpp"
#include <cstddef>
#include <cstdint>
#include "../../bytecode/OpCode.hpp"
#include "../../../errors/TypeException.hpp"
#include "../../../errors/AccessViolationException.hpp"
#include "../../../ast/nodes/expressions/VariableNode.hpp"
#include "../../../ast/nodes/classes/SuperMemberAccessNode.hpp"
#include "../../../ast/nodes/classes/SuperMemberAssignmentNode.hpp"
#include "../../../ast/nodes/classes/ThisConstructorCallNode.hpp"

// `super(...)` / `this(...)` constructor calls and `super.m()`, `super.f`,
// `super.f = v` (split out of ClassCompiler_Member.cpp, which passed the
// 500-line limit).
namespace vm::compiler::visitors
{
    const runtimeTypes::klass::ConstructorDefinition* ClassCompiler::emitConstructorDelegation(
        bytecode::OpCode opcode, ast::ASTNode* node, const std::vector<std::unique_ptr<ast::ASTNode>>& arguments,
        const std::shared_ptr<runtimeTypes::klass::ClassDefinition>& target, const std::string& targetType)
    {
        const std::string currentClassName = ctx.currentClassNode ? ctx.currentClassNode->getClassName() : "";
        std::vector<uint64_t> operands{ctx.program.getConstantPool().addString(currentClassName), arguments.size()};
        const runtimeTypes::klass::ConstructorDefinition* constructor = nullptr;
        std::unordered_map<std::string, std::string> bindings;
        if (target)
        {
            if (ctx.compileTimeValidator)
            {
                ctx.compileTimeValidator->validateConstructorExists(target->getName(), arguments.size(),
                                                                    node->getLocation());
            }
            bindings = types::SupertypeProjector(*ctx.env).ownerBindings(targetType, target->getName())
                           .value_or(std::unordered_map<std::string, std::string>{});
            // The class's own type parameters can be the parent's arguments
            // (`extends Crate<Item>`).
            std::unordered_set<std::string> typeParameters;
            for (const auto& parameter : target->getGenericParameters()) typeParameters.insert(parameter.name);
            if (ctx.currentClassNode)
            {
                for (const auto& parameter : ctx.currentClassNode->getGenericParameters())
                    typeParameters.insert(parameter.name);
            }
            constructor = overload::ConstructorSelector(ctx, *paramValidator).select(
                *target, arguments, bindings, typeParameters, node->getLocation());
            if (constructor)
            {
                validateConstructorAccess(target->getName(), *constructor, node->getLocation());
            }
        }
        for (size_t i = 0; i < arguments.size(); ++i)
        {
            emitConstructorArgument(arguments[i].get(), i, constructor, bindings);
        }
        if (target)
        {
            overload::ConstructorSelector::appendSignature(ctx, operands, *target, constructor);
        }
        ctx.emitter.emitWithLocation(opcode, operands, node);
        // MYT-738: a constructor returns `this`, which nobody reads here.
        ctx.emitter.emitWithLocation(bytecode::OpCode::POP, node);
        return constructor;
    }

    void ClassCompiler::requireThisCallEnds(const runtimeTypes::klass::ConstructorDefinition& target,
                                            const std::string& className, const ast::SourceLocation& location)
    {
        const std::string& start = ctx.functionFrameManager.currentFrame().functionName;
        const std::string first = registration::MemberLinkName::constructor(target.getParametersWithTypes(), className);
        for (std::string called = first; called != start;)
        {
            const auto next = thisCallTargets.find(called);
            if (next == thisCallTargets.end())
            {
                thisCallTargets[start] = first;
                return;
            }
            called = next->second;
        }
        throw errors::TypeException("'this(...)' never ends: this constructor of '" + className + "' calls itself",
                                    location);
    }

    value::Value ClassCompiler::compileSuperConstructorCall(ast::SuperConstructorCallNode* node)
    {
        const auto parent = ctx.currentClassNode ? types::declaredParentClass(*ctx.env, *ctx.currentClassNode) : nullptr;
        emitConstructorDelegation(bytecode::OpCode::SUPER_CONSTRUCTOR, node, node->getArguments(), parent,
                                  parent ? ctx.currentClassNode->getParentClassName() : "");
        return std::monostate{};
    }

    value::Value ClassCompiler::compileThisConstructorCall(ast::ThisConstructorCallNode* node)
    {
        const std::string className = ctx.currentClassNode ? ctx.currentClassNode->getClassName() : "";
        const auto* called = emitConstructorDelegation(
            bytecode::OpCode::THIS_CONSTRUCTOR, node, node->getArguments(),
            className.empty() ? nullptr : ctx.env->findClass(className), className);
        if (called) requireThisCallEnds(*called, className, node->getLocation());
        return std::monostate{};
    }

    value::Value ClassCompiler::compileSuperMethodCall(ast::SuperMethodCallNode* node)
    {
        if (tryCompileSuperGetClass(node))
        {
            return std::monostate{};  // MYT-547
        }
        std::string methodName = node->getMethodName();

        // Validate access modifiers for super method calls
        if (ctx.currentClassNode) {
            auto classRegistry = ctx.env->getClassRegistry();
            if (classRegistry) {
                auto classDef = classRegistry->findClass(ctx.currentClassNode->getClassName());
                if (classDef && classDef->hasParentClass()) {
                    auto parentClass = classDef->getParentClass();
                    while (parentClass) {
                        auto method = parentClass->getMethod(methodName);
                        if (method) {
                            if (method->getAccessModifier() == ast::AccessModifier::PRIVATE) {
                                throw errors::AccessViolationException(
                                    "Cannot call private method '" + methodName + "' from parent class '" +
                                    parentClass->getName() + "' in child class '" + classDef->getName() + "'",
                                    node->getLocation()
                                );
                            }
                            break;
                        }
                        parentClass = parentClass->hasParentClass() ? parentClass->getParentClass() : nullptr;
                    }
                }
            }
        }

        ast::MethodCallNode& call = node->asCallOnSuper();
        const auto& arguments = call.getArguments();
        const std::string parentType = ctx.currentClassNode ? ctx.currentClassNode->getParentClassName() : "";
        const std::string receiverType = parentType.empty() ? "Object" : parentType;
        types::ObjectMethodFallback::requireArgumentCount(*ctx.env, {receiverType}, methodName, arguments.size(),
                                                          node->getLocation());
        validateReceiverMethodExists(receiverType, methodName, arguments.size(), node->getLocation());
        const std::string callName = ImplicitReceiverCall::compileArguments(ctx, *overloadResolver, parentType, call);

        std::string currentClassName = ctx.currentClassNode ? ctx.currentClassNode->getClassName() : "";
        size_t classNameIndex = ctx.program.getConstantPool().addString(currentClassName);
        size_t methodNameIndex = ctx.program.getConstantPool().addString(callName);

        ctx.emitter.emitWithLocation(bytecode::OpCode::SUPER_INVOKE,
                         std::vector<uint64_t>{
                             static_cast<uint64_t>(classNameIndex),
                             static_cast<uint64_t>(methodNameIndex),
                             static_cast<uint64_t>(arguments.size())
                         }, node);

        return std::monostate{};
    }

    // `super.f` takes f from the nearest class above that declares it.
    void ClassCompiler::requireAccessibleSuperField(const std::string& memberName,
                                                    const ast::SourceLocation& location) const
    {
        const auto current = ctx.currentClassNode ? ctx.env->findClass(ctx.currentClassNode->getClassName()) : nullptr;
        for (auto parent = current ? current->getParentClass() : nullptr; parent; parent = parent->getParentClass())
        {
            const auto field = parent->getField(memberName);
            if (field && field->getAccessModifier() == ast::AccessModifier::PRIVATE)
            {
                throw errors::AccessViolationException(
                    "Cannot access private field '" + memberName + "' from parent class '" +
                    parent->getName() + "' in child class '" + current->getName() + "'", location);
            }
            if (field)
            {
                return;
            }
        }
    }

    value::Value ClassCompiler::compileSuperMemberAccess(ast::SuperMemberAccessNode* node)
    {
        std::string memberName = node->getMemberName();
        FieldExistenceCheck(ctx).superField(memberName, node->getLocation());
        requireAccessibleSuperField(memberName, node->getLocation());

        std::string currentClassName = ctx.currentClassNode ? ctx.currentClassNode->getClassName() : "";
        size_t classNameIndex = ctx.program.getConstantPool().addString(currentClassName);
        size_t memberNameIndex = ctx.program.getConstantPool().addString(memberName);

        ctx.emitter.emitWithLocation(bytecode::OpCode::SUPER_GET_FIELD,
                         std::vector<uint64_t>{
                             static_cast<uint64_t>(classNameIndex),
                             static_cast<uint64_t>(memberNameIndex)
                         }, node);

        return std::monostate{};
    }

    value::Value ClassCompiler::compileSuperMemberAssignment(ast::SuperMemberAssignmentNode* node)
    {
        std::string memberName = node->getMemberName();
        FieldExistenceCheck(ctx).superField(memberName, node->getLocation());
        requireAccessibleSuperField(memberName, node->getLocation());

        auto currentClass = ctx.currentClassNode ? ctx.env->findClass(ctx.currentClassNode->getClassName()) : nullptr;
        const std::string parentType = currentClass ? currentClass->getParentClassName() : "";
        FieldStoreCheck(ctx).checkFinal(parentType, memberName, /*throughThis*/ false, node->getLocation());
        compileFieldValue(parentType, memberName, node->getValue());
        if (currentClass)
        {
            FieldStoreCheck(ctx).checkStore(parentType, memberName, node->getValue(), node->getLocation());
        }
        ctx.nullNarrowing.invalidate(types::NullFactKey::ofSuperField(memberName));
        if (ctx.currentStatement != node)
        {
            // SUPER_SET_FIELD consumes the value; something reads it here.
            ctx.emitter.emitWithLocation(bytecode::OpCode::DUP, node);
        }

        std::string currentClassName = ctx.currentClassNode ? ctx.currentClassNode->getClassName() : "";
        size_t classNameIndex = ctx.program.getConstantPool().addString(currentClassName);
        size_t memberNameIndex = ctx.program.getConstantPool().addString(memberName);

        ctx.emitter.emitWithLocation(bytecode::OpCode::SUPER_SET_FIELD,
                         std::vector<uint64_t>{
                             static_cast<uint64_t>(classNameIndex),
                             static_cast<uint64_t>(memberNameIndex)
                         }, node);

        return std::monostate{};
    }
}
