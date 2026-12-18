#include "InvocationPlan.hpp"
#include <cstddef>
#include "MemberTypes.hpp"
#include "MirrorRecords.hpp"
#include "ReflectionContext.hpp"
#include "../../environment/Environment.hpp"
#include "../../environment/registry/InterfaceDefinition.hpp"

namespace reflection
{
    namespace
    {
        using EnvPtr = std::shared_ptr<environment::Environment>;
        using vm::runtime::utils::CallBoundary;

        // The erased type of a closed view's type argument ("Int",
        // "Map<String, Int>" -> "Map"); it names no type parameter.
        std::string erasedArgument(ReflectionContext& context, const ::types::UnifiedTypePtr& type)
        {
            return MemberTypes::erasedName(context, type, TypeScope{});
        }

        ParameterCheck checkFor(ReflectionContext& context, const MemberTypes::TypePtr& type, const TypeScope& scope,
                                bool nullable, const InvocationPlan::Substitution& substitution, const EnvPtr& env)
        {
            ParameterCheck check;
            check.nullable = nullable;
            check.generic = MemberTypes::isTypeParameter(context, type, scope);
            const auto bound = check.generic ? substitution.find(type->getName()) : substitution.end();
            check.typeName = bound != substitution.end() && bound->second
                ? erasedArgument(context, bound->second)
                : MemberTypes::erasedName(context, type, scope);
            check.slot = CallBoundary::classify(check.typeName);
            if (check.slot.kind == CallBoundary::Kind::Reference && env)
            {
                auto iface = env->findInterface(check.typeName);
                check.functional = iface && iface->isFunctionalInterface();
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
                                                              int64_t methodId, const EnvPtr& env)
    {
        auto plan = std::make_shared<InvocationPlan>();
        TypeScope scope;
        scope.ownerHandle = method.declaringClass;
        scope.method = method.method.get();
        scope.methodHandle = methodId;
        const auto types = MemberTypes::parameterTypes(*method.method);
        const Substitution none;
        for (size_t i = 0; i < types.size(); ++i)
        {
            plan->parameters.push_back(
                checkFor(context, types[i], scope, method.method->isParameterNullable(i), none, env));
        }
        plan->declaringName = ownerName(context, method.declaringClass);
        plan->displayName = describe(plan->declaringName + "." + method.methodName, plan->parameters);
        return plan;
    }

    std::shared_ptr<InvocationPlan> InvocationPlan::forField(ReflectionContext& context, const FieldMirror& field,
                                                             const EnvPtr& env)
    {
        auto plan = std::make_shared<InvocationPlan>();
        TypeScope scope;
        scope.ownerHandle = field.declaringClass;
        const Substitution none;
        plan->parameters.push_back(checkFor(context, MemberTypes::fieldType(*field.field), scope,
                                            MemberTypes::fieldNullable(*field.field), none, env));
        plan->declaringName = ownerName(context, field.declaringClass);
        plan->displayName = plan->declaringName + "." + field.fieldName;
        return plan;
    }

    std::shared_ptr<InvocationPlan> InvocationPlan::forConstructor(ReflectionContext& context,
                                                                   const ConstructorMirror& ctor,
                                                                   const Substitution& substitution,
                                                                   const EnvPtr& env)
    {
        auto plan = std::make_shared<InvocationPlan>();
        TypeScope scope;
        scope.ownerHandle = ctor.declaringClass;
        const auto types = MemberTypes::parameterTypes(*ctor.constructor);
        const auto nullable = MemberTypes::parameterNullable(*ctor.constructor);
        for (size_t i = 0; i < types.size(); ++i)
        {
            plan->parameters.push_back(
                checkFor(context, types[i], scope, i < nullable.size() && nullable[i], substitution, env));
        }
        plan->declaringName = ownerName(context, ctor.declaringClass);
        plan->displayName = describe("new " + context.canonicalClassName(ctor.instantiatedClass), plan->parameters);
        plan->instantiated = context.getClass(ctor.instantiatedClass);
        plan->typeBindings = context.typeBindingsOf(ctor.instantiatedClass);
        return plan;
    }
}
