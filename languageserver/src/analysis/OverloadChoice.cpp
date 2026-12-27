#include "OverloadChoice.hpp"

#include "OperationTypes.hpp"
#include "ReceiverTypeResolver.hpp"
#include "TypeNames.hpp"

#include "../../../mType/ast/nodes/expressions/ArrayLiteralNode.hpp"
#include "../../../mType/ast/nodes/expressions/BoolNode.hpp"
#include "../../../mType/ast/nodes/expressions/FloatNode.hpp"
#include "../../../mType/ast/nodes/expressions/IntegerNode.hpp"
#include "../../../mType/ast/nodes/expressions/LambdaNode.hpp"
#include "../../../mType/ast/nodes/expressions/NullNode.hpp"
#include "../../../mType/ast/nodes/expressions/StringNode.hpp"
#include "../../../mType/environment/Environment.hpp"
#include "../../../mType/environment/registry/ClassDefinition.hpp"
#include "../../../mType/environment/registry/FunctionDefinition.hpp"
#include "../../../mType/environment/registry/FunctionRegistry.hpp"
#include "../../../mType/environment/registry/MethodDefinition.hpp"
#include "../../../mType/types/TypeConversionUtils.hpp"
#include "../../../mType/vm/compiler/overload/AccessibleOverloads.hpp"
#include "../../../mType/vm/compiler/types/OperandKind.hpp"
#include "../../../mType/vm/compiler/types/TypeValidator.hpp"

#include <algorithm>

namespace mtype::lsp::analysis
{
    namespace
    {
        using value::ParameterType;
        using value::ValueType;
        using vm::compiler::overload::AccessibleOverloads;
        using vm::compiler::overload::OverloadResolver;

        ParameterType parameterTypeNamed(const std::string& spelled, const environment::Environment& env)
        {
            using ::types::TypeConversionUtils;
            if (TypeConversionUtils::isNullableType(spelled)) {
                auto type = parameterTypeNamed(TypeConversionUtils::stripNullable(spelled), env);
                type.nullable = true;
                return type;
            }
            const std::string& name = spelled;
            if (name == "int") return ParameterType(ValueType::INT);
            if (name == "float") return ParameterType(ValueType::FLOAT);
            if (name == "bool") return ParameterType(ValueType::BOOL);
            if (name == "string") return ParameterType(ValueType::STRING);
            if (isArrayTypeName(name)) return ParameterType::forArray(name);
            return env.findInterface(name) ? ParameterType::forInterface(name) : ParameterType::forClass(name);
        }
    }

    OverloadChoice::OverloadChoice(const environment::Environment& env, const ReceiverTypeResolver& resolver)
        : env_(env), resolver_(resolver)
    {
    }

    const MethodHit* OverloadChoice::method(const std::vector<MethodHit>& hits, const Call& call) const
    {
        std::vector<const MethodHit*> fitting;
        for (const auto& hit : hits) {
            if (hit.params.size() == call.arguments.size()) fitting.push_back(&hit);
        }
        if (fitting.empty()) return nullptr;

        // The compiler picks a method of an interface by the number of its
        // parameters too.
        const bool signature = std::any_of(fitting.begin(), fitting.end(),
                                           [](const MethodHit* hit) { return !hit->method; });
        const auto arguments = fitting.size() > 1 && !signature ? argumentTypes(call) : std::nullopt;
        if (!arguments) return fitting.front();

        AccessibleOverloads::Overloads overloads;
        for (const auto* hit : fitting) overloads.push_back(hit->method);
        auto callSite = callSiteOf(fitting, call.callerClass);
        const auto validator = resolver_.typeValidator();
        callSite.caller.validator = &validator;
        const auto resolve = [&](const AccessibleOverloads::Overloads& among) {
            return OverloadResolver::resolveMethodOverload(among, *arguments, call.typeArguments, env_, callSite);
        };
        const auto result = resolve(AccessibleOverloads(env_, call.callerClass)
            .forCall(overloads, env_.findClass(fitting.front()->owner), [&](const auto& accessible) {
                const auto among = resolve(accessible);
                return among.hasViableCandidates && !among.nullArgument;
            }));
        const auto chosen = std::find_if(fitting.begin(), fitting.end(), [&](const MethodHit* hit) {
            return !result.isAmbiguous && hit->method == result.selectedOverload;
        });
        return chosen == fitting.end() ? fitting.front() : *chosen;
    }

    OverloadResolver::CallSite OverloadChoice::callSiteOf(const std::vector<const MethodHit*>& hits,
                                                          const std::string& callerClass) const
    {
        OverloadResolver::CallSite callSite;
        for (const auto* hit : hits) {
            auto& bindings = callSite.bindings[hit->method.get()];
            bindings = hit->typeArgs;
            const auto owner = env_.findClass(hit->owner);
            if (!owner) continue;
            for (const auto& parameter : owner->getGenericParameters()) {
                // In the class itself its T is a type like any other.
                if (hit->owner == callerClass && !hit->isStatic) bindings.emplace(parameter.name, parameter.name);
                if (!bindings.contains(parameter.name)) callSite.open.insert(parameter.name);
            }
        }
        return callSite;
    }

    std::shared_ptr<runtimeTypes::global::FunctionDefinition> OverloadChoice::function(const std::string& name,
                                                                                       const Call& call) const
    {
        const auto registry = env_.getFunctionRegistry();
        if (!registry) return nullptr;
        auto fitting = registry->getAllFunctionOverloads(name);
        std::erase_if(fitting, [&](const auto& overload) {
            return !overload || overload->getParameters().size() != call.arguments.size();
        });
        if (fitting.empty()) return nullptr;

        const auto arguments = fitting.size() > 1 ? argumentTypes(call) : std::nullopt;
        if (!arguments) return fitting.front();
        const auto validator = resolver_.typeValidator();
        const auto result =
            OverloadResolver::resolveFunctionOverload(fitting, *arguments, call.typeArguments, env_, {{}, &validator});
        return result.isAmbiguous || !result.selectedOverload ? fitting.front() : result.selectedOverload;
    }

    std::optional<std::vector<ParameterType>> OverloadChoice::argumentTypes(const Call& call) const
    {
        std::vector<ParameterType> types;
        types.reserve(call.arguments.size());
        for (const auto& argument : call.arguments) {
            const auto type = argumentType(argument.get());
            if (!type) return std::nullopt;
            types.push_back(*type);
        }
        return types;
    }

    std::optional<ParameterType> OverloadChoice::argumentType(const ast::ASTNode* argument) const
    {
        namespace nodes = ast::nodes::expressions;
        if (dynamic_cast<const nodes::IntegerNode*>(argument)) return ParameterType(ValueType::INT);
        if (dynamic_cast<const nodes::FloatNode*>(argument)) return ParameterType(ValueType::FLOAT);
        if (dynamic_cast<const nodes::BoolNode*>(argument)) return ParameterType(ValueType::BOOL);
        if (dynamic_cast<const nodes::StringNode*>(argument)) return ParameterType(ValueType::STRING);
        if (dynamic_cast<const nodes::NullNode*>(argument)) return ParameterType(ValueType::NULL_TYPE);
        if (const auto* lambda = dynamic_cast<const nodes::LambdaNode*>(argument)) {
            return ParameterType::forLambda(lambda->getParameters().size());
        }
        const auto operand = [this](const ast::ASTNode* node) { return argumentType(node); };
        const vm::compiler::types::OperandKinds kinds(env_, nullptr);
        if (const auto type = argument ? operationType(*argument, operand, kinds) : std::nullopt) return type;
        const std::string name = typeNameOf(resolver_.resolve(argument));
        if (const auto* literal = dynamic_cast<const nodes::ArrayLiteralNode*>(argument)) {
            std::vector<ParameterType> elements;
            for (const auto& element : literal->getElements()) {
                elements.push_back(argumentType(element.get()).value_or(ParameterType(ValueType::OBJECT)));
            }
            return ParameterType::forArrayLiteral(name, std::move(elements));
        }
        if (name.empty()) return std::nullopt;
        return parameterTypeNamed(name, env_);
    }
}
