#include "ObjectInstanceHelper.hpp"
#include "../VirtualMachine.hpp"
#include "../../MethodSignature.hpp"
#include "../../../environment/registry/SignatureUtils.hpp"
#include "../../../value/SmallArgsBuffer.hpp"
#include "../../../value/ValueShim.hpp"
#include "../../../errors/RuntimeException.hpp"
#include "../../../debugger/DebugHookHelper.hpp"
#include "../../../errors/SourceLocation.hpp"
#include "../../../environment/registry/ClassDefinition.hpp"
#include "../../../types/TypeConversionUtils.hpp"
#include "../utils/EqualsOverload.hpp"
#include "../utils/FrameLayout.hpp"
#include "../utils/NativeObjectMethods.hpp"

namespace vm::runtime
{
    // MYT-726: the nearest ancestor of `cls` that has the method, and that
    // ancestor's name; {nullptr, ""} when none does. Only the direct parent was
    // asked, so super.m() failed for a method a grandparent declares.
    std::pair<std::shared_ptr<runtimeTypes::klass::MethodDefinition>, std::string>
    ObjectInstanceHelper::findSuperMethod(const runtimeTypes::klass::ClassDefinition& cls,
                                          const std::string& methodName, size_t argCount) const {
        constexpr int MAX_DEPTH = 64;
        std::string parentName = cls.getParentClassName();
        // MYT-721: the compiler names the overload it chose ("Parent::m/int").
        // That lookup walks up by itself; a bare name is the first of its arity.
        if (runtimeTypes::klass::SignatureUtils::hasSignature(methodName)) {
            const auto parent = environment->getClassRegistry()->findClass(
                ::types::TypeConversionUtils::extractBaseTypeName(parentName));
            if (parent) {
                const auto found = parent->findInstanceMethodForCallNameCached(methodName, argCount);
                return {found.method, found.definingClassName};
            }
        }
        for (int depth = 0; depth < MAX_DEPTH && !parentName.empty(); ++depth) {
            // "BaseContainer<T>" -> "BaseContainer"
            const std::string baseName = ::types::TypeConversionUtils::extractBaseTypeName(parentName);
            auto ancestor = environment->getClassRegistry()->findClass(baseName);
            if (!ancestor) {
                throw errors::RuntimeException("Parent class not found: " + baseName);
            }
            if (auto method = ancestor->findMethod(methodName, argCount)) {
                return {method, baseName};
            }
            parentName = ancestor->getParentClassName();
        }
        return {nullptr, std::string()};
    }

    void ObjectInstanceHelper::handleSuperInvoke(const bytecode::BytecodeProgram::Instruction& instr) {
        // Compiler emits: (classNameIndex, methodNameIndex, argCount)
        // operand[0] = current class name (the class whose method we're executing)
        // operand[1] = method name
        // operand[2] = argument count
        const std::string& currentClassName = context.program->getConstantPool().getString(instr.inlineOperands[0]);
        const std::string& methodName = context.program->getConstantPool().getString(instr.inlineOperands[1]);
        size_t argCount = instr.inlineOperands[2];

        // MYT-196: small-buffer-optimized args buffer.
        value::SmallArgsBuffer args(argCount);
        for (size_t i = argCount; i > 0; --i) {
            args[i - 1] = context.stackManager->pop();
        }

        // MYT-208: accept stack-promoted `this`.
        if (context.callStack.empty() || !context.callStack.back().getThisInstanceRaw()) {
            throw errors::RuntimeException("SUPER_INVOKE can only be called from within an instance context");
        }

        auto& currentFrame = context.callStack.back();
        value::Value thisValue = currentFrame.thisInstanceRaw
            ? value::makeStackObjectValue(currentFrame.thisInstanceRaw)
            : value::Value(currentFrame.thisInstance);
        auto* instanceRaw = currentFrame.getThisInstanceRaw();

        // IMPORTANT: Use currentClassName from operand, NOT instance->getClassDefinition().
        // This prevents infinite recursion in multi-level inheritance
        // (e.g., AdvancedService -> DerivedService -> BaseService).
        auto classDef = environment->getClassRegistry()->findClass(currentClassName);
        if (!classDef) {
            throw errors::RuntimeException("Current class not found: " + currentClassName);
        }

        if (!classDef->hasParentClass()) {
            throw errors::RuntimeException("Class " + classDef->getName() + " has no parent class");
        }

        const auto [method, ownerName] = findSuperMethod(*classDef, methodName, argCount);

        // An `equals(Point other)` does not run on another object (EqualsOverload).
        const bool runsObjectEquals = utils::EqualsOverload::rejects(
            methodName, {method, ownerName, std::string()}, *instanceRaw, args.span(), environment);
        const MethodBody body = method && !runsObjectEquals ? findMethodBody(*method, ownerName) : MethodBody{};

        // MYT-726: Object's own toString / equals / hashCode run natively, as a
        // call on the object does (lib/Object.mt's bodies when it is imported).
        if (!body.function && (!method || runsObjectEquals || ownerName == "Object")) {
            value::Value result;
            if (utils::NativeObjectMethods::tryInvoke(thisValue, *instanceRaw,
                                                      runtimeTypes::klass::SignatureUtils::extractSimpleName(methodName),
                                                      args.span(), environment, vm, context.program, result)) {
                context.stackManager->push(std::move(result));
                return;
            }
        }
        if (!method) {
            throw errors::RuntimeException("Method not found in parent class " +
                                         ::types::TypeConversionUtils::extractBaseTypeName(classDef->getParentClassName()) +
                                         ": " + runtimeTypes::klass::SignatureUtils::extractSimpleName(methodName) + " with " + std::to_string(argCount) + " arguments");
        }

        if (!body.function) {
            throw errors::RuntimeException("Parent method '" + body.qualifiedName + "' has no bytecode.");
        }

        enterSuperMethod(body, ownerName, thisValue, args.span());
    }

    ObjectInstanceHelper::MethodBody ObjectInstanceHelper::findMethodBody(
        const runtimeTypes::klass::MethodDefinition& method, const std::string& ownerName) const {
        // Use MethodSignature to build the mangled name; eliminates manual
        // signature building and 'this' confusion for overloaded methods.
        auto signature = vm::MethodSignature::fromMethodDefinition(&method);
        MethodBody body{signature.toMangledName(ownerName, false), nullptr, context.program,
                        context.callStack.back().programIndex};
        body.function = context.program->getFunction(body.qualifiedName);

        const auto& loaded = vm->getLoadedPrograms();
        for (size_t i = 0; i < loaded.size() && !body.function; ++i) {
            if (auto function = loaded[i]->getFunction(body.qualifiedName)) {
                body = {body.qualifiedName, function, loaded[i], i};
            }
        }
        return body;
    }

    void ObjectInstanceHelper::enterSuperMethod(const MethodBody& body, const std::string& ownerName,
                                                const value::Value& thisValue, std::span<const value::Value> args) {
        size_t frameBase = context.stackManager->size();

        // MYT-208: push receiver Value preserving the storage tag.
        context.stackManager->push(thisValue);
        for (const value::Value& arg : args) {
            context.stackManager->push(arg);
        }
        utils::reserveLocals(*context.stackManager, *body.function, 1 + args.size());

        CallFrame frame;
        frame.returnAddress = context.instructionPointer;
        frame.frameBase = frameBase;
        frame.localBase = frameBase;
        // MYT-197: intern on the target program.
        frame.functionName = body.program->internFrameName(body.qualifiedName);
        // MYT-208: tag-branch `this` ownership for the parent method frame.
        frame.thisInstanceRaw = context.callStack.back().thisInstanceRaw;
        frame.thisInstance = context.callStack.back().thisInstance;
        frame.definingClassName = ownerName;
        frame.programIndex = body.programIndex;

        context.pushCallFrame(std::move(frame));
        context.stats.functionCalls++;
        context.program = body.program;

        reportSuperMethodEntry(body.qualifiedName, body.function->startOffset);
        context.instructionPointer = body.function->startOffset - 1;
    }

    void ObjectInstanceHelper::reportSuperMethodEntry(const std::string& qualifiedName, size_t startOffset) const {
        if (!debugger::DebugHookHelper::isDebuggingEnabled()) {
            return;
        }
        // The call's own location, else the method's first instruction's.
        auto location = context.program->getSourceLocation(context.instructionPointer);
        if (!location) {
            location = context.program->getSourceLocation(startOffset);
        }
        debugger::DebugHookHelper::enterFunctionHook(
            qualifiedName, location ? errors::SourceLocation(location->filename, location->line, location->column)
                                    : errors::SourceLocation());
    }

    void ObjectInstanceHelper::handleSuperGetField(const bytecode::BytecodeProgram::Instruction& instr) {
        // operand[0] = current class name (the class whose method we're executing)
        // operand[1] = member/field name
        const std::string& currentClassName = context.program->getConstantPool().getString(instr.inlineOperands[0]);
        const std::string& memberName = context.program->getConstantPool().getString(instr.inlineOperands[1]);

        // MYT-208: accept stack-promoted `this`.
        if (context.callStack.empty() || !context.callStack.back().getThisInstanceRaw()) {
            throw errors::RuntimeException("SUPER_GET_FIELD can only be called from within an instance context");
        }

        auto* instance = context.callStack.back().getThisInstanceRaw();

        auto classDef = environment->getClassRegistry()->findClass(currentClassName);
        if (!classDef) {
            throw errors::RuntimeException("Current class not found: " + currentClassName);
        }

        if (!classDef->hasParentClass()) {
            throw errors::RuntimeException("Class " + classDef->getName() + " has no parent class");
        }

        // MYT-212: walk parent chain for the first ancestor that declares the
        // field, then read its OWN slot. The previous code called
        // instance->getFieldValue(name), which routes via the instance's
        // runtime class (Child) and so returned the most-derived (shadowed)
        // value — exactly what super.x is supposed to skip.
        auto parent = classDef->getParentClass();
        std::shared_ptr<runtimeTypes::klass::ClassDefinition> owner;
        auto current = parent;
        int depth = 0;
        while (current && depth < 20) {
            if (current->getField(memberName)) {
                owner = current;
                break;
            }
            current = current->getParentClass();
            ++depth;
        }
        if (!owner) {
            throw errors::RuntimeException("Field '" + memberName + "' not found in parent class chain of " + currentClassName);
        }

        size_t slot = owner->getOwnFieldIndex(memberName);
        if (slot == SIZE_MAX) {
            throw errors::RuntimeException("Field '" + memberName + "' has no indexed slot in " + owner->getName());
        }

        context.stackManager->push(instance->getFieldByIndex(slot));
    }

    void ObjectInstanceHelper::handleSuperSetField(const bytecode::BytecodeProgram::Instruction& instr) {
        // operand[0] = current class name (the class whose method we're executing)
        // operand[1] = member/field name
        const std::string& currentClassName = context.program->getConstantPool().getString(instr.inlineOperands[0]);
        const std::string& memberName = context.program->getConstantPool().getString(instr.inlineOperands[1]);

        // MYT-208: accept stack-promoted `this`.
        if (context.callStack.empty() || !context.callStack.back().getThisInstanceRaw()) {
            throw errors::RuntimeException("SUPER_SET_FIELD can only be called from within an instance context");
        }

        auto* instance = context.callStack.back().getThisInstanceRaw();

        auto classDef = environment->getClassRegistry()->findClass(currentClassName);
        if (!classDef) {
            throw errors::RuntimeException("Current class not found: " + currentClassName);
        }

        if (!classDef->hasParentClass()) {
            throw errors::RuntimeException("Class " + classDef->getName() + " has no parent class");
        }

        value::Value assignValue = context.stackManager->pop();

        // MYT-212: write to parent's OWN slot (see handleSuperGetField for rationale).
        auto parent = classDef->getParentClass();
        std::shared_ptr<runtimeTypes::klass::ClassDefinition> owner;
        auto current = parent;
        int depth = 0;
        while (current && depth < 20) {
            if (current->getField(memberName)) {
                owner = current;
                break;
            }
            current = current->getParentClass();
            ++depth;
        }
        if (!owner) {
            throw errors::RuntimeException("Field '" + memberName + "' not found in parent class chain of " + currentClassName);
        }

        size_t slot = owner->getOwnFieldIndex(memberName);
        if (slot == SIZE_MAX) {
            throw errors::RuntimeException("Field '" + memberName + "' has no indexed slot in " + owner->getName());
        }

        instance->setFieldByIndex(slot, assignValue);
    }
}
