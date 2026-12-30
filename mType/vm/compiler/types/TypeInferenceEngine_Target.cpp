#include "TypeInferenceEngine.hpp"
#include <algorithm>
#include <cstddef>
#include <utility>
#include "BoxOperatorPlan.hpp"
#include "ConditionalType.hpp"
#include "DiamondSpelling.hpp"
#include "NullFlowPreview.hpp"
#include "NullableSpelling.hpp"
#include "TypeArgumentInference.hpp"
#include "../overload/DiamondCallee.hpp"
#include "../overload/TargetTypeArguments.hpp"
#include "../../../ast/nodes/classes/MethodCallNode.hpp"
#include "../../../ast/nodes/classes/NewNode.hpp"
#include "../../../ast/nodes/classes/SuperMethodCallNode.hpp"
#include "../../../ast/nodes/expressions/AwaitExpression.hpp"
#include "../../../ast/nodes/expressions/TernaryExpNode.hpp"
#include "../../../ast/nodes/functions/FunctionCallNode.hpp"
#include "../../../errors/TypeException.hpp"
#include "../../../types/TypeConversionUtils.hpp"
#include "../../../types/TypeSubstitutionService.hpp"

// MYT-752: what a call, or a `new K<>(...)`, is where a type is expected that its
// arguments alone do not give.
namespace vm::compiler::types
{
    using ::types::TypeConversionUtils;
    using ast::nodes::expressions::TernaryExpNode;
    using overload::TargetTypeArguments;

    std::string TypeInferenceEngine::classNameFor(ast::ASTNode* value, const std::string& target) const
    {
        const InferenceScope scope(*this);
        const std::string own = inferExpressionClassName(value);
        const std::string wanted = TypeConversionUtils::stripNullable(target);
        if (own.empty() || wanted.empty() || own == wanted || !typeValidator ||
            typeValidator->classifyObjectAssignment(wanted, own) == TypeValidator::ObjectAssignability::Ok)
        {
            return own;
        }
        const std::string type = typeForTarget(value, wanted);
        return type.empty() ? own : type;
    }

    std::string TypeInferenceEngine::typeForTarget(ast::ASTNode* value, const std::string& target) const
    {
        const std::string wanted = TypeConversionUtils::stripNullable(target);
        const bool saysTypeArguments =
            wanted.find('<') != std::string::npos || TypeConversionUtils::hasArraySuffix(wanted);
        const bool isCompiled = resolvedTypes && resolvedTypes->contains(value);
        if (!saysTypeArguments || isCompiled || !environment || !typeValidator)
        {
            return "";
        }
        const InferenceScope scope(*this);
        const auto known = answerMemo.find(value);
        if (known != answerMemo.end() && known->second.forTargets.contains(wanted))
        {
            return known->second.forTargets.at(wanted);
        }
        const auto classDef = diamondClass(value);
        auto* conditional = dynamic_cast<TernaryExpNode*>(value);
        const std::string type = conditional ? conditionalForTarget(conditional, wanted)
            : classDef ? diamondForTarget(static_cast<const ast::NewNode&>(*value), *classDef, wanted)
                       : callForTarget(value, wanted);
        answerMemo[value].forTargets[wanted] = type;
        return type;
    }

    std::string TypeInferenceEngine::conditionalForTarget(TernaryExpNode* conditional, const std::string& target) const
    {
        for (const bool holds : {true, false})
        {
            ast::ASTNode* branch = holds ? conditional->getTrueExpression() : conditional->getFalseExpression();
            NullFlowPreview flow(nullNarrowingTracker, *this);
            flow.enterBranch(conditional->getCondition(), holds);
            const std::string type = classNameFor(branch, target);
            const bool fits = type.empty()
                ? isEffectivelyNullLiteral(branch) || inferExpressionType(branch) == value::ValueType::VOID
                : typeValidator->classifyObjectAssignment(target, type) == TypeValidator::ObjectAssignability::Ok;
            if (!fits || isRefusedByArguments(branch, target))
            {
                return "";
            }
        }
        return target;
    }

    // A `K` whose T is unknown fits any `K<...>`, but its arguments may not.
    bool TypeInferenceEngine::isRefusedByArguments(ast::ASTNode* value, const std::string& target) const
    {
        const auto classDef = diamondClass(value);
        const std::string own = classDef ? inferExpressionClassName(value) : "";
        const bool isKnown = own.find('<') != std::string::npos && !DiamondSpelling::isIn(own);
        if (!classDef || isKnown || !typeForTarget(value, target).empty())
        {
            return false;
        }
        const Signature signature = overload::DiamondCallee(*environment, *classDef, nullptr).asFunction();
        return !TypeArgumentInference(*environment, *typeValidator)
                    .saidByTarget({signature.genericTypeParameters, signature.returnType}, target)
                    .empty();
    }

    std::shared_ptr<runtimeTypes::klass::ClassDefinition> TypeInferenceEngine::diamondClass(
        const ast::ASTNode* value) const
    {
        const auto* created = dynamic_cast<const ast::NewNode*>(value);
        const auto classDef = created && environment && DiamondSpelling::isDiamond(created->getClassName())
            ? environment->findClass(TypeConversionUtils::extractBaseTypeName(created->getClassName())) : nullptr;
        return classDef && !classDef->getGenericParameters().empty() ? classDef : nullptr;
    }

    std::string TypeInferenceEngine::diamondForTarget(const ast::NewNode& created,
                                                      const runtimeTypes::klass::ClassDefinition& classDef,
                                                      const std::string& target) const
    {
        for (const auto* constructor : constructorsFor(created, classDef))
        {
            const overload::DiamondCallee callee(*environment, classDef, constructor);
            const Signature& signature = callee.asFunction();
            if (const auto found =
                    typeArgumentsForTarget(signature, signature.returnType, target, created.getArguments(), true))
            {
                return callee.typeOf(callee.typeArguments(*found));
            }
        }
        return "";
    }

    std::string TypeInferenceEngine::callForTarget(ast::ASTNode* value, const std::string& target) const
    {
        auto* awaited = dynamic_cast<ast::nodes::expressions::AwaitExpression*>(value);
        const auto call = openCallOf(awaited ? awaited->getExpressionPtr() : value);
        if (!call)
        {
            return "";
        }
        const std::string result = awaited
            ? TypeArgumentInference(*environment, *typeValidator).awaited(call->signature.returnType)
            : call->signature.returnType;
        const auto found = typeArgumentsForTarget(call->signature, result, target, call->arguments, false);
        return found ? ::types::TypeSubstitutionService().resolveGenericType(result, *found) : "";
    }

    std::optional<TypeInferenceEngine::OpenCall> TypeInferenceEngine::openCallOf(ast::ASTNode* call) const
    {
        auto* funcCall = dynamic_cast<ast::FunctionCallNode*>(call);
        if (auto* methodCall = funcCall ? callOnThis(funcCall) : ast::nodes::classes::methodCallOf(call))
        {
            auto signature = methodCall->hasGenericTypeArguments()
                ? std::nullopt : genericMethodSignature(methodCall, resolveMethodCallReceiverClassName(methodCall));
            return signature ? std::make_optional(OpenCall{std::move(*signature), methodCall->getArguments()})
                             : std::nullopt;
        }
        const auto* function = funcCall && !funcCall->hasGenericTypeArguments() ? findCallMetadata(funcCall) : nullptr;
        return function && !function->genericTypeParameters.empty()
            ? std::make_optional(OpenCall{*function, funcCall->getArguments()}) : std::nullopt;
    }

    std::optional<TypeInferenceEngine::TypeArguments> TypeInferenceEngine::typeArgumentsForTarget(
        const Signature& callee, const std::string& result, const std::string& target, const Arguments& arguments,
        bool mayStayOpen) const
    {
        return TargetTypeArguments(*environment, {typeParameterMayBeNull, typeValidator})
            .of(callee, result, target,
                {inferArgumentParameterTypes(arguments), argumentTypeNames(arguments, callee, mayStayOpen)});
    }

    TypeInferenceEngine::Widen TypeInferenceEngine::widenFor(const Arguments& arguments, bool mayStayOpen) const
    {
        return mayStayOpen ? Widen::OR_LEAVE_OPEN : hasDiamond(arguments) ? Widen::TO_SHARED : Widen::NO;
    }

    bool TypeInferenceEngine::hasDiamond(const Arguments& arguments) const
    {
        return std::any_of(arguments.begin(), arguments.end(),
                           [this](const auto& argument) { return diamondClass(argument.get()) != nullptr; });
    }

    std::vector<std::string> TypeInferenceEngine::withOpenDiamonds(const Arguments& arguments,
                                                                   std::vector<std::string> types) const
    {
        for (size_t i = 0; i < arguments.size(); ++i)
        {
            const auto classDef = types[i].empty() ? nullptr : diamondClass(arguments[i].get());
            types[i] = classDef ? DiamondSpelling::of(classDef->getName()) : types[i];
        }
        return types;
    }

    TypeInferenceEngine::TypeArguments TypeInferenceEngine::typeArgumentsSaid(
        const Arguments& arguments, const Signature& callee, const std::vector<std::string>& types,
        const ast::SourceLocation& location, Widen widen) const
    {
        const ArgumentTypes given{
            widen != Widen::NO || hasDiamond(arguments) ? inferArgumentParameterTypes(arguments)
                                                        : std::vector<value::ParameterType>{}, types};
        if (const auto adapted = adaptedToOthers(arguments, callee, given))
        {
            return *adapted;
        }
        try
        {
            const auto said = TypeArgumentInference(*environment, *typeValidator).fromArguments(callee, types, location);
            const bool isTaken = widen == Widen::NO || whenTaken(said, callee, given, widen);
            return isTaken ? said : widerTypeArguments(callee, given, widen).value_or(said);
        }
        catch (const errors::TypeException&)
        {
            const auto wider = widen == Widen::NO ? std::nullopt : widerTypeArguments(callee, given, widen);
            if (!wider)
            {
                throw;
            }
            return *wider;
        }
    }

    std::optional<TypeInferenceEngine::TypeArguments> TypeInferenceEngine::adaptedToOthers(
        const Arguments& arguments, const Signature& callee, const ArgumentTypes& given) const
    {
        const auto openTypes = withOpenDiamonds(arguments, given.names);
        if (openTypes == given.names)
        {
            return std::nullopt;
        }
        const TargetTypeArguments inference(*environment, {typeParameterMayBeNull, typeValidator});
        if (const auto found = inference.with({}, callee, {given.types, given.names}))
        {
            return found;
        }
        const auto found = inference.with({}, callee, {given.types, openTypes});
        const auto shared = found ? sharedTypeArguments(callee, given.names, true) : TypeArguments{};
        const bool saysAll = found && std::all_of(shared.begin(), shared.end(), [&](const auto& bound) {
            return found->contains(bound.first);
        });
        return saysAll ? found : std::nullopt;
    }

    std::optional<TypeInferenceEngine::TypeArguments> TypeInferenceEngine::widerTypeArguments(
        const Signature& callee, const ArgumentTypes& given, Widen widen) const
    {
        for (const bool ofTypeArguments : {true, false})
        {
            const auto shared = sharedTypeArguments(callee, given.names, ofTypeArguments);
            const bool isKnown =
                std::none_of(shared.begin(), shared.end(), [](const auto& bound) { return bound.second.empty(); });
            auto found = isKnown ? whenTaken(shared, callee, given, widen) : std::nullopt;
            found = found || !isKnown ? found : takingNull(shared, callee, given, widen);
            if (found)
            {
                return found;
            }
        }
        return widen == Widen::OR_LEAVE_OPEN
            ? whenTaken({}, callee, {given.types, withoutPrimitives(callee, given.names)}, widen) : std::nullopt;
    }

    std::optional<TypeInferenceEngine::TypeArguments> TypeInferenceEngine::takingNull(
        const TypeArguments& said, const Signature& callee, const ArgumentTypes& given, Widen widen) const
    {
        std::vector<std::string> names;
        std::vector<std::string> types;
        for (const auto& [typeParameter, type] : said)
        {
            names.push_back(typeParameter);
            types.push_back(type);
        }
        for (const auto& nullable : NullableSpelling::takingNull(types))
        {
            TypeArguments wider;
            for (size_t i = 0; i < names.size(); ++i)
            {
                wider[names[i]] = nullable[i];
            }
            if (const auto found = whenTaken(std::move(wider), callee, given, widen))
            {
                return found;
            }
        }
        return std::nullopt;
    }

    std::optional<TypeInferenceEngine::TypeArguments> TypeInferenceEngine::whenTaken(
        TypeArguments said, const Signature& callee, const ArgumentTypes& given, Widen widen) const
    {
        for (auto& [typeParameter, type] : said)
        {
            // The T of an object is a class, and `new Pair<Float>(1, 2.5)` is an error.
            const std::string box = widen == Widen::OR_LEAVE_OPEN ? boxOfPrimitive(valueTypeOfName(type)) : "";
            type = !box.empty() && environment->findClass(box) ? box : type;
        }
        return TargetTypeArguments(*environment, {typeParameterMayBeNull, typeValidator})
            .with(said, callee, {given.types, given.names});
    }

    std::vector<std::string> TypeInferenceEngine::withoutPrimitives(const Signature& callee,
                                                                    std::vector<std::string> types)
    {
        const size_t count = std::min(types.size(), callee.parameterTypes.size());
        const auto& bounds = callee.genericTypeParameterBounds;
        for (size_t t = 0; t < callee.genericTypeParameters.size(); ++t)
        {
            const auto isOfParameter = [&](size_t i) {
                return TypeConversionUtils::stripNullable(callee.parameterTypes[i]) == callee.genericTypeParameters[t];
            };
            bool hasPrimitive = false;
            for (size_t i = 0; i < count; ++i)
            {
                hasPrimitive = hasPrimitive || (isOfParameter(i) && ConditionalType::isPrimitive(types[i]));
            }
            const bool isBounded = t < bounds.size() && !bounds[t].empty();
            for (size_t i = 0; i < count && hasPrimitive && !isBounded; ++i)
            {
                types[i] = isOfParameter(i) ? "" : types[i];
            }
        }
        return types;
    }

    TypeInferenceEngine::TypeArguments TypeInferenceEngine::saidByOne(const Signature& callee,
                                                                      const std::vector<std::string>& alone) const
    {
        try
        {
            return TypeArgumentInference(*environment, *typeValidator).fromArguments(callee, alone, {});
        }
        catch (const errors::TypeException&)
        {
            return {};  // A `Pair<Dog, Cat>` for a `Pair<T, T>`.
        }
    }

    TypeInferenceEngine::TypeArguments TypeInferenceEngine::sharedTypeArguments(
        const Signature& callee, const std::vector<std::string>& types, bool ofTypeArguments) const
    {
        TypeArguments shared;
        for (size_t i = 0; i < types.size(); ++i)
        {
            std::vector<std::string> alone(types.size());
            alone[i] = types[i];
            for (const auto& [typeParameter, type] : saidByOne(callee, alone))
            {
                const auto [known, isFirst] = shared.emplace(typeParameter, type);
                known->second = isFirst ? type : sharedType(known->second, type, ofTypeArguments);
            }
        }
        return shared;
    }

    std::string TypeInferenceEngine::sharedType(const std::string& left, const std::string& right,
                                                bool ofTypeArguments) const
    {
        const std::string base = TypeConversionUtils::extractBaseTypeName(left);
        const bool isSameClass = base == TypeConversionUtils::extractBaseTypeName(right);
        if (isSameClass && (DiamondSpelling::isDiamond(left) || DiamondSpelling::isDiamond(right)))
        {
            return DiamondSpelling::isDiamond(left) ? right : left;
        }
        const ::types::TypeSubstitutionService substitution;
        const auto ofLeft = substitution.extractTypeArguments(left);
        const auto ofRight = substitution.extractTypeArguments(right);
        if (left != right && ofTypeArguments && !ofLeft.empty() && ofLeft.size() == ofRight.size() &&
            isSameClass && !TypeConversionUtils::hasArraySuffix(left) && !TypeConversionUtils::hasArraySuffix(right))
        {
            std::string shared;
            for (size_t i = 0; i < ofLeft.size(); ++i)
            {
                const std::string type = sharedType(ofLeft[i], ofRight[i], true);
                if (type.empty())
                {
                    return "";
                }
                shared += (i == 0 ? "" : ",") + type;
            }
            return base + "<" + shared + ">";
        }
        const auto shared = ConditionalType(*environment, *typeValidator)
                                .of({left, TypeConversionUtils::isNullableType(left)},
                                    {right, TypeConversionUtils::isNullableType(right)});
        return left == right ? left : shared.type + (shared.mayBeNull ? "?" : "");
    }

    std::string TypeInferenceEngine::typeSharedWithDiamond(TernaryExpNode* ternary, const std::string& left,
                                                           const std::string& right) const
    {
        const auto leftClass = diamondClass(ternary->getTrueExpression());
        const auto rightClass = diamondClass(ternary->getFalseExpression());
        if ((!leftClass && !rightClass) || left == right || left.empty() || right.empty() || left == "null" ||
            right == "null" || ConditionalType::isPrimitive(left) || ConditionalType::isPrimitive(right))
        {
            return "";
        }
        std::vector<std::string> types{left, right};
        types.push_back(leftClass && leftClass == rightClass ? sharedType(left, right, true) : "");
        std::erase_if(types, [](const std::string& type) { return type.empty() || DiamondSpelling::isIn(type); });
        for (size_t known = types.size(), i = 0; i < known; ++i)
        {
            for (const auto& nullable : NullableSpelling::takingNull({types[i]}))
            {
                types.push_back(TypeConversionUtils::stripNullable(nullable.front()));
            }
        }
        const auto shared = std::find_if(types.begin(), types.end(), [&](const std::string& type) {
            return isBranchFor(ternary, true, type) && isBranchFor(ternary, false, type);
        });
        return shared != types.end() ? *shared
            : leftClass == rightClass ? DiamondSpelling::of(leftClass->getName())
                                      : "";
    }

    bool TypeInferenceEngine::isBranchFor(TernaryExpNode* ternary, bool holds, const std::string& type) const
    {
        const std::string own = conditionalBranch(ternary, holds).type;
        ast::ASTNode* branch = holds ? ternary->getTrueExpression() : ternary->getFalseExpression();
        NullFlowPreview flow(nullNarrowingTracker, *this);
        flow.enterBranch(ternary->getCondition(), holds);
        if (own == type || !typeForTarget(branch, type).empty())
        {
            return true;
        }
        const bool isOpen = diamondClass(branch) || openCallOf(branch) || dynamic_cast<TernaryExpNode*>(branch);
        return !isOpen && typeValidator->classifyObjectAssignment(type, own) == TypeValidator::ObjectAssignability::Ok;
    }

    bool TypeInferenceEngine::diamondsMayBe(TernaryExpNode* ternary, const std::string& type) const
    {
        const InferenceScope scope(*this);
        return (!diamondClass(ternary->getTrueExpression()) || isBranchFor(ternary, true, type)) &&
            (!diamondClass(ternary->getFalseExpression()) || isBranchFor(ternary, false, type));
    }

    bool TypeInferenceEngine::takesArguments(const Signature& callee, const TypeArguments& typeArguments,
                                             const Arguments& arguments) const
    {
        const InferenceScope scope(*this);
        return TargetTypeArguments(*environment, {typeParameterMayBeNull, typeValidator})
            .fits(typeArguments, callee, inferArgumentParameterTypes(arguments));
    }
}
