#include "InvocationPlan.hpp"
#include <cstddef>
#include "MemberTypes.hpp"
#include "MirrorRecords.hpp"
#include "ReflectionContext.hpp"
#include "../../environment/Environment.hpp"
#include "../../environment/registry/FunctionalMethod.hpp"
#include "../../environment/registry/SignatureUtils.hpp"

namespace reflection
{
    namespace
    {
        using EnvPtr = std::shared_ptr<environment::Environment>;
        using runtimeTypes::klass::FunctionalMethod;
        using vm::runtime::utils::CallBoundary;

        // The erased type of a closed view's type argument ("Int",
        // "Map<String, Int>" -> "Map"); it names no type parameter.
        std::string erasedArgument(ReflectionContext& context, const ::types::UnifiedTypePtr& type)
        {
            return MemberTypes::erasedName(context, type, TypeScope{});
        }

        // MYT-551 / MYT-558: a class type parameter the declaring view binds
        // (T of Box<Int>) is checked against its argument; it stays `generic`
        // (a raw primitive passes raw, as compiled calls pass it). Any other
        // type is checked against its erasure.
        ParameterCheck checkFor(ReflectionContext& context, const MemberTypes::TypePtr& type, const TypeScope& scope,
                                bool nullable, const EnvPtr& env)
        {
            ParameterCheck check;
            check.nullable = nullable;
            check.generic = MemberTypes::isTypeParameter(context, type, scope);
            const auto bound = MemberTypes::argumentOf(type, scope);
            check.typeName = bound ? erasedArgument(context, bound) : MemberTypes::erasedName(context, type, scope);
            check.slot = CallBoundary::classify(check.typeName);
            if (check.slot.kind == CallBoundary::Kind::Reference && env)
            {
                auto iface = env->findInterface(check.typeName);
                check.functional = iface && FunctionalMethod::of(*env, *iface);
            }
            return check;
        }

        std::string ownerName(ReflectionContext& context, int64_t handle)
        {
            if (auto classDef = context.getClass(handle)) return classDef->getName();
            if (auto iface = context.getInterface(handle)) return iface->getName();
            return "?";
        }

        std::string describe(const std::string& name, const std::vector<ParameterCheck>& parameters)
        {
            std::string text = name + "(";
            for (size_t i = 0; i < parameters.size(); ++i)
            {
                text += (i > 0 ? ", " : "") + parameters[i].typeName;
            }
            return text + ")";
        }
    }

    std::shared_ptr<InvocationPlan> InvocationPlan::forMethod(ReflectionContext& context, const MethodMirror& method,
                                                              const EnvPtr& env)
    {
        auto plan = std::make_shared<InvocationPlan>();
        const Substitution arguments = context.typeArgumentsOf(method.declaringClass);
        TypeScope scope;
        scope.ownerHandle = method.openDeclaringClass;
        scope.method = method.method.get();
        scope.methodHandle = context.canonicalMethodId(method);
        scope.arguments = &arguments;
        const auto types = MemberTypes::parameterTypes(*method.method);
        for (size_t i = 0; i < types.size(); ++i)
        {
            plan->parameters.push_back(checkFor(context, types[i], scope, method.method->isParameterNullable(i), env));
        }
        // The raw declarer resolves the call target; the view names it in messages.
        plan->declaringName = ownerName(context, method.openDeclaringClass);
        plan->displayName =
            describe(context.canonicalClassName(method.declaringClass) + "." + method.methodName, plan->parameters);
        return plan;
    }

    ParameterCheck InvocationPlan::forArrayElement(const std::string& elementName, const EnvPtr& env)
    {
        std::string name = elementName.empty()
            ? std::string("Object") : runtimeTypes::klass::SignatureUtils::signatureType(elementName);
        const bool isArrayName = name.size() > 2 && name.ends_with("[]");
        if (const size_t open = name.find('<'); !isArrayName && open != std::string::npos)
        {
            name = name.substr(0, open);
        }
        ParameterCheck check;
        check.slot = CallBoundary::classify(name);
        if (check.slot.kind == CallBoundary::Kind::Reference && !isArrayName && env && !env->findClass(name) &&
            !env->findInterface(name))
        {
            name = "Object";
            check.slot = CallBoundary::classify(name);
        }
        check.typeName = name;
        check.nullable = check.slot.kind != CallBoundary::Kind::Primitive;
        if (check.slot.kind == CallBoundary::Kind::Reference && env)
        {
            auto iface = env->findInterface(name);
            check.functional = iface && FunctionalMethod::of(*env, *iface);
        }
        return check;
    }

    ParameterCheck InvocationPlan::forDeclaredType(const std::string& typeName, const EnvPtr& env)
    {
        const bool nullable = typeName.ends_with('?');
        ParameterCheck check = forArrayElement(nullable ? typeName.substr(0, typeName.size() - 1) : typeName, env);
        check.nullable = nullable;
        return check;
    }

    std::shared_ptr<InvocationPlan> InvocationPlan::forField(ReflectionContext& context, const FieldMirror& field,
                                                             const EnvPtr& env)
    {
        auto plan = std::make_shared<InvocationPlan>();
        const Substitution arguments = context.typeArgumentsOf(field.declaringClass);
        TypeScope scope;
        scope.ownerHandle = field.openDeclaringClass;
        scope.arguments = &arguments;
        plan->parameters.push_back(checkFor(context, MemberTypes::fieldType(*field.field), scope,
                                            MemberTypes::fieldNullable(*field.field), env));
        plan->declaringName = ownerName(context, field.openDeclaringClass);
        plan->displayName = context.canonicalClassName(field.declaringClass) + "." + field.fieldName;
        return plan;
    }

    std::shared_ptr<InvocationPlan> InvocationPlan::forConstructor(ReflectionContext& context,
                                                                   const ConstructorMirror& ctor, const EnvPtr& env)
    {
        auto plan = std::make_shared<InvocationPlan>();
        const Substitution arguments = context.typeArgumentsOf(ctor.declaringClass);
        TypeScope scope;
        scope.ownerHandle = ctor.openDeclaringClass;
        scope.arguments = &arguments;
        const auto types = MemberTypes::parameterTypes(*ctor.constructor);
        const auto nullable = MemberTypes::parameterNullable(*ctor.constructor);
        for (size_t i = 0; i < types.size(); ++i)
        {
            plan->parameters.push_back(checkFor(context, types[i], scope, i < nullable.size() && nullable[i], env));
        }
        plan->declaringName = ownerName(context, ctor.openDeclaringClass);
        plan->displayName = describe("new " + context.canonicalClassName(ctor.declaringClass), plan->parameters);
        plan->instantiated = context.getClass(ctor.declaringClass);
        plan->typeBindings = context.typeBindingsOf(ctor.declaringClass);
        return plan;
    }
}
