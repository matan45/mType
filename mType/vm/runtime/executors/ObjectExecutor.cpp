#include "ObjectExecutor.hpp"
#include "ObjectInstanceHelper.hpp"
#include "../VirtualMachine.hpp"
#include "../utils/ErrorLocationHelper.hpp"
#include "../utils/BoxingUtils.hpp"
#include "../../../value/ValueObject.hpp"
#include "../../../value/ObjectInstancePool.hpp"

namespace vm::runtime
{
    ObjectExecutor::ObjectExecutor(ExecutionContext& ctx,
                                   std::shared_ptr<environment::Environment> env,
                                   VirtualMachine* vmPtr)
        : context(ctx)
        , environment(std::move(env))
        , vm(vmPtr)
        , instanceHelper(std::make_unique<ObjectInstanceHelper>(ctx, environment, vmPtr))
    {}

    ObjectExecutor::~ObjectExecutor() = default;

    void ObjectExecutor::handleNewObject(const bytecode::BytecodeProgram::Instruction& instr) {
        instanceHelper->handleNewObject(instr);
    }

    void ObjectExecutor::handleNewStack(const bytecode::BytecodeProgram::Instruction& instr) {
        instanceHelper->handleNewStack(instr);
    }

    void ObjectExecutor::handleNewValueObject(const bytecode::BytecodeProgram::Instruction& instr) {
        if (instr.numOperands() >= 2)
        {
            const std::string& className =
                context.program->getConstantPool().getString(instr.inlineOperands[0]);
            size_t argCount = instr.inlineOperands[1];

            if (argCount == 1 &&
                value::classNameToPrimitiveTag(className) != value::PrimitiveTypeTag::NONE)
            {
                value::Value arg = context.stackManager->peek();
                value::Value boxed;
                if (utils::tryCreatePrimitiveValueObject(
                        className, std::span<const value::Value>(&arg, 1),
                        environment.get(), boxed))
                {
                    context.stackManager->pop();
                    context.stackManager->push(std::move(boxed));
                    return;
                }
            }
        }

        // Non-primitive value object construction uses the regular object path.
        // The following OBJECT_TO_VALUE bytecode converts the instance.
        instanceHelper->handleNewObject(instr);
    }

    void ObjectExecutor::handleObjectToValue(const bytecode::BytecodeProgram::Instruction& /*instr*/) {
        value::Value topValue = context.stackManager->pop();

        if (!value::isObject(topValue)) {
            // Already a ValueObject or not an object — push it back unchanged.
            context.stackManager->push(topValue);
            return;
        }

        context.stackManager->push(value::Value(value::asObject(topValue)->toValueObject()));
    }

    // MYT-631: the instance a call on a value object runs on, made explicit
    // (invokeValueObjectMethod builds the same one and drops it after the
    // call). Here it stays on the stack, so the compiler can turn it back
    // into a value object once the method has changed it.
    void ObjectExecutor::handleValueToObject(const bytecode::BytecodeProgram::Instruction& /*instr*/) {
        const value::Value top = context.stackManager->peek(0);
        if (!value::isValueObject(top)) {
            return;  // null, or already an instance: the call that follows deals with it
        }
        const auto valueObj = value::asValueObject(top);
        if (!valueObj || !valueObj->getClassDefinition()) {
            return;
        }
        auto instance = value::ObjectInstancePool::getInstance().acquire(valueObj->getClassDefinition());
        instance->loadFromValueObject(*valueObj);
        context.stackManager->pop();
        context.stackManager->push(value::Value(instance));
    }

    // MYT-319: handleGetField / handleSetField / handleInlineSetField /
    // handleInlineGetField bodies live in ObjectExecutor.hpp for dispatch
    // inlining. handleGetFieldTyped / handleSetFieldTyped are in
    // ObjectExecutor_Fields.cpp.

    void ObjectExecutor::handleGetStatic(const bytecode::BytecodeProgram::Instruction& instr) {
        if (instr.numOperands() == 0) {
            utils::ErrorLocationHelper::throwRuntimeError(context, "GET_STATIC requires operand");
        }

        const std::string& qualifiedName = context.program->getConstantPool().getString(instr.inlineOperands[0]);

        size_t colonPos = qualifiedName.find("::");
        if (colonPos == std::string::npos) {
            utils::ErrorLocationHelper::throwRuntimeError(context,
                "GET_STATIC requires qualified name (ClassName::fieldName): " + qualifiedName);
        }

        std::string className = qualifiedName.substr(0, colonPos);
        std::string fieldName = qualifiedName.substr(colonPos + 2);

        auto classRegistry = environment->getClassRegistry();
        auto classDef = classRegistry->findClass(className);
        if (!classDef) {
            utils::ErrorLocationHelper::throwRuntimeError(context, "Class not found: " + className);
        }

        auto fieldDef = classDef->getField(fieldName);
        if (!fieldDef) {
            throw errors::FieldNotFoundException(fieldName, className);
        }

        if (!fieldDef->isStatic()) {
            utils::ErrorLocationHelper::throwRuntimeError(context,
                "Field '" + fieldName + "' is not static");
        }

        auto accessContext = createAccessContext(className, false);
        validation::AccessValidator::validateFieldAccess(fieldName, fieldDef->getAccessModifier(), accessContext);

        value::Value fieldValue = fieldDef->getValue();
        context.stackManager->push(fieldValue);
    }

    void ObjectExecutor::handleSetStatic(const bytecode::BytecodeProgram::Instruction& instr) {
        if (instr.numOperands() == 0) {
            utils::ErrorLocationHelper::throwRuntimeError(context, "SET_STATIC requires operand");
        }

        const std::string& qualifiedName = context.program->getConstantPool().getString(instr.inlineOperands[0]);
        value::Value newValue = context.stackManager->pop();

        size_t colonPos = qualifiedName.find("::");
        if (colonPos == std::string::npos) {
            utils::ErrorLocationHelper::throwRuntimeError(context,
                "SET_STATIC requires qualified name (ClassName::fieldName): " + qualifiedName);
        }

        std::string className = qualifiedName.substr(0, colonPos);
        std::string fieldName = qualifiedName.substr(colonPos + 2);

        auto classRegistry = environment->getClassRegistry();
        auto classDef = classRegistry->findClass(className);
        if (!classDef) {
            utils::ErrorLocationHelper::throwRuntimeError(context, "Class not found: " + className);
        }

        auto fieldDef = classDef->getField(fieldName);
        if (!fieldDef) {
            throw errors::FieldNotFoundException(fieldName, className);
        }

        if (!fieldDef->isStatic()) {
            utils::ErrorLocationHelper::throwRuntimeError(context,
                "Field '" + fieldName + "' is not static");
        }

        if (fieldDef->isFinal()) {
            // Allow initialization of final fields when not yet initialized.
            if (fieldDef->isInitialized()) {
                utils::ErrorLocationHelper::throwRuntimeError(context,
                    "Cannot assign to final static field '" + qualifiedName + "'");
            }
        }

        // A static initializer runs in global scope, for its class. Any other
        // store there is checked by the compiler
        // (FieldStoreCheck::checkStaticAccessFromGlobalScope).
        if (!isGlobalScope()) {
            auto accessContext = createAccessContext(className, true);
            validation::AccessValidator::validateFieldAccess(fieldName, fieldDef->getAccessModifier(), accessContext);
        }

        fieldDef->setValue(newValue);
    }

    void ObjectExecutor::handleSuperConstructor(const bytecode::BytecodeProgram::Instruction& instr) {
        instanceHelper->handleSuperConstructor(instr);
    }

    void ObjectExecutor::handleThisConstructor(const bytecode::BytecodeProgram::Instruction& instr) {
        instanceHelper->handleThisConstructor(instr);
    }

    void ObjectExecutor::handleSuperInvoke(const bytecode::BytecodeProgram::Instruction& instr) {
        instanceHelper->handleSuperInvoke(instr);
    }

    void ObjectExecutor::handleSuperGetField(const bytecode::BytecodeProgram::Instruction& instr) {
        instanceHelper->handleSuperGetField(instr);
    }

    void ObjectExecutor::handleSuperSetField(const bytecode::BytecodeProgram::Instruction& instr) {
        instanceHelper->handleSuperSetField(instr);
    }

    std::string ObjectExecutor::getCurrentClassName() {
        if (!context.callStack.empty()) {
            // Use the defining class from the CallFrame, not the runtime class.
            // Critical for private field access validation in inheritance.
            if (!context.callStack.back().definingClassName.empty()) {
                return context.callStack.back().definingClassName;
            }
            // Fallback to instance class if defining class not set (e.g., for constructors).
            // MYT-208: also accept stack-promoted `this` (NEW_STACK ctor frames).
            if (auto* rawThis = context.callStack.back().getThisInstanceRaw()) {
                return rawThis->getClassDefinition()->getName();
            } else {
                // Fallback: extract class name from function name (static methods).
                // MYT-197: resolve the interned handle before splitting.
                const std::string& funcName = vm->frameName(context.callStack.back());
                size_t colonPos = funcName.find("::");
                if (colonPos != std::string::npos) {
                    return funcName.substr(0, colonPos);
                }
            }
        }
        return "";
    }

    bool ObjectExecutor::runsInClass(const std::string& className) {
        // Compared where it is: a field access asks this.
        if (!context.callStack.empty() && !context.callStack.back().definingClassName.empty()) {
            return context.callStack.back().definingClassName == className;
        }
        return getCurrentClassName() == className;
    }

    bool ObjectExecutor::isSubclass(const std::string& derivedClass, const std::string& baseClass) {
        if (derivedClass.empty()) return false;
        auto currentClass = environment->getClassRegistry()->findClass(derivedClass);
        while (currentClass && currentClass->hasParentClass()) {
            std::string parentClassName = currentClass->getParentClassName();

            // Strip generic type parameters if present, e.g., "Container<T>" -> "Container".
            std::string baseParentName = parentClassName;
            size_t genericStart = parentClassName.find('<');
            if (genericStart != std::string::npos) {
                baseParentName = parentClassName.substr(0, genericStart);
            }

            if (parentClassName == baseClass || baseParentName == baseClass) {
                return true;
            }

            auto parentClass = environment->getClassRegistry()->findClass(baseParentName);
            currentClass = parentClass;
        }
        return false;
    }

    bool ObjectExecutor::isGlobalScope() {
        // MYT-197: compare interned handles (integer compare) instead of std::strings.
        return context.callStack.empty() ||
               (getCurrentClassName().empty() &&
                context.callStack.back().functionName == context.program->internFrameName("__script_main__"));
    }

    void ObjectExecutor::requireFieldAccess(const utils::FieldBinding& field, const std::string& fieldName) {
        // A class may use its own fields: nearly every access needs no context.
        if (field.isPublic() || runsInClass(field.owner->getName())) return;
        validation::AccessValidator::validateFieldAccess(
            fieldName, field.definition->getAccessModifier(), createAccessContext(field.owner->getName(), false));
    }

    validation::AccessContext ObjectExecutor::createAccessContext(
        const std::string& targetClassName,
        bool isSetter
    )
    {
        std::string currentClassName = getCurrentClassName();
        bool isSameClass = (currentClassName == targetClassName);
        // The parent-chain walk is skipped for the same class: the validator
        // only asks isSubclass when the classes differ (protected access), and
        // isSubclass(X, X) is false anyway. Every `this.field` in a method ran
        // the walk, so field access slowed with each ancestor (MYT-573 put two
        // abstract bases under every collection).
        bool isSubclassCheck = !isSameClass && isSubclass(currentClassName, targetClassName);

        return validation::AccessContext(
            currentClassName,
            targetClassName,
            isSameClass,
            isSubclassCheck,
            isSetter,
            context.program,
            context.instructionPointer
        );
    }
}
