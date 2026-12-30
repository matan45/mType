#include "ObjectInstanceHelper.hpp"
#include "../VirtualMachine.hpp"
#include "../../../value/ObjectInstancePool.hpp"
#include "../../../errors/RuntimeException.hpp"
#include "../../../errors/TypeException.hpp"
#include "../../../gc/GC.hpp"

namespace vm::runtime
{
    namespace
    {
        // Parse type arguments with proper bracket depth tracking so nested
        // generics like "Container<HashMap<String, List<Int>>>" split correctly.
        std::vector<std::string> parseTypeArguments(const std::string& typeArgsStr)
        {
            std::vector<std::string> typeArgs;
            std::string current;
            int depth = 0;

            for (char c : typeArgsStr)
            {
                if (c == '<')
                {
                    depth++;
                    current += c;
                }
                else if (c == '>')
                {
                    depth--;
                    current += c;
                }
                else if (c == ',' && depth == 0)
                {
                    if (!current.empty())
                    {
                        size_t start = current.find_first_not_of(" \t");
                        size_t end = current.find_last_not_of(" \t");
                        if (start != std::string::npos && end != std::string::npos)
                        {
                            typeArgs.push_back(current.substr(start, end - start + 1));
                        }
                    }
                    current.clear();
                }
                else
                {
                    current += c;
                }
            }

            if (!current.empty())
            {
                size_t start = current.find_first_not_of(" \t");
                size_t end = current.find_last_not_of(" \t");
                if (start != std::string::npos && end != std::string::npos)
                {
                    typeArgs.push_back(current.substr(start, end - start + 1));
                }
            }

            return typeArgs;
        }
    }

    ObjectInstanceHelper::ObjectInstanceHelper(ExecutionContext& ctx,
                                               std::shared_ptr<environment::Environment> env,
                                               VirtualMachine* vmPtr)
        : context(ctx)
        , environment(std::move(env))
        , vm(vmPtr)
    {
    }

    std::string ObjectInstanceHelper::parseGenericTypeArguments(const std::string& fullClassName,
                                                               std::unordered_map<std::string, std::string>& genericTypeBindings)
    {
        std::string baseClassName = fullClassName;
        size_t genericStart = fullClassName.find('<');

        if (genericStart == std::string::npos) {
            return baseClassName;
        }

        baseClassName = fullClassName.substr(0, genericStart);
        size_t genericEnd = fullClassName.rfind('>');
        if (genericEnd == std::string::npos || genericEnd <= genericStart) {
            return baseClassName;
        }

        std::string typeArgsStr = fullClassName.substr(genericStart + 1, genericEnd - genericStart - 1);

        std::vector<std::string> typeArgs = parseTypeArguments(typeArgsStr);

        for (const auto& typeArg : typeArgs) {
            if (typeArg.empty()) {
                throw errors::TypeException("Invalid empty type argument for generic class '" + baseClassName + "'");
            }

            if (typeArg == "void" && baseClassName == "Promise") {
                continue;
            }

            // PURE OOP: Primitives are allowed as generic type arguments and
            // are treated as their Box class equivalents (Int, Float, Bool, String).
        }

        if (!environment) {
            throw errors::RuntimeException("Environment not available when parsing generic type arguments for class: " + baseClassName);
        }

        auto classRegistry = environment->getClassRegistry();
        if (!classRegistry) {
            throw errors::RuntimeException("Class registry not available when parsing generic type arguments for class: " + baseClassName);
        }

        auto classDef = classRegistry->findClass(baseClassName);
        if (!classDef) {
            throw errors::RuntimeException("Class definition not found when parsing generic type arguments for class: " + baseClassName);
        }

        const auto& genericParams = classDef->getGenericParameters();

        for (size_t i = 0; i < genericParams.size() && i < typeArgs.size(); ++i) {
            genericTypeBindings[genericParams[i].name] = typeArgs[i];
        }

        return baseClassName;
    }

    std::shared_ptr<runtimeTypes::klass::ObjectInstance> ObjectInstanceHelper::createObjectInstance(
        const std::string& baseClassName,
        const std::unordered_map<std::string, std::string>& genericTypeBindings)
    {
        auto classRegistry = environment->getClassRegistry();
        if (!classRegistry) {
            throw errors::RuntimeException("Class registry not available");
        }

        auto classDef = classRegistry->findClass(baseClassName);
        if (!classDef) {
            throw errors::RuntimeException("Class not found: " + baseClassName);
        }

        auto instance = value::ObjectInstancePool::getInstance().acquire(classDef, genericTypeBindings);
        instance->initializeFields();

        // GC: Register the newly created object with the garbage collector.
        instance->registerWithGC();

        return instance;
    }

    std::string ObjectInstanceHelper::getCurrentClassName() {
        if (!context.callStack.empty()) {
            // The class whose code runs, not the class of `this`.
            if (!context.callStack.back().definingClassName.empty()) {
                return context.callStack.back().definingClassName;
            }
            // MYT-208: accept stack-promoted `this`.
            if (auto* rawThis = context.callStack.back().getThisInstanceRaw()) {
                return rawThis->getClassDefinition()->getName();
            }
            const std::string& funcName = vm->frameName(context.callStack.back());
            size_t colonPos = funcName.find("::");
            if (colonPos != std::string::npos) {
                return funcName.substr(0, colonPos);
            }
        }
        return "";
    }

    bool ObjectInstanceHelper::isSubclass(const std::string& derivedClass, const std::string& baseClass) {
        if (derivedClass.empty()) return false;
        auto currentClass = environment->getClassRegistry()->findClass(derivedClass);
        while (currentClass && currentClass->hasParentClass()) {
            std::string parentClassName = currentClass->getParentClassName();

            std::string baseParentClassName = parentClassName;
            size_t genericStart = parentClassName.find('<');
            if (genericStart != std::string::npos) {
                baseParentClassName = parentClassName.substr(0, genericStart);
            }

            if (baseParentClassName == baseClass) {
                return true;
            }
            auto parentClass = environment->getClassRegistry()->findClass(baseParentClassName);
            currentClass = parentClass;
        }
        return false;
    }

    validation::AccessContext ObjectInstanceHelper::createAccessContext(
        const std::string& targetClassName,
        bool isSetter)
    {
        std::string currentClassName = getCurrentClassName();
        bool isSameClass = (currentClassName == targetClassName);
        // The parent-chain walk is skipped for the same class: the validator
        // only asks isSubclass when the classes differ (protected access), and
        // isSubclass(X, X) is false anyway. Every `this.field` in a method ran
        // the walk, so field access slowed with each ancestor (MYT-573 put two
        // abstract bases under every collection).
        bool isSubclassCheck = !isSameClass && isSubclass(currentClassName, targetClassName);

        // Allow SET during static field initialization in global scope.
        if (currentClassName.empty() && context.callStack.empty() && isSetter) {
            isSameClass = true;
        }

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
