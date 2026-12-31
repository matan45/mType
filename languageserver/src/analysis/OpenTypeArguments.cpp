#include "OpenTypeArguments.hpp"

#include "CompletionScope.hpp"
#include "MemberHits.hpp"
#include "OperandTypes.hpp"
#include "TypeHierarchy.hpp"
#include "TypeNames.hpp"

#include "../../../mType/ast/nodes/classes/MethodCallNode.hpp"
#include "../../../mType/ast/nodes/expressions/ArrayLiteralNode.hpp"
#include "../../../mType/ast/nodes/expressions/LambdaNode.hpp"
#include "../../../mType/ast/nodes/expressions/TernaryExpNode.hpp"
#include "../../../mType/ast/nodes/functions/FunctionCallNode.hpp"
#include "../../../mType/environment/Environment.hpp"
#include "../../../mType/environment/registry/ClassDefinition.hpp"
#include "../../../mType/environment/registry/ClassRegistry.hpp"
#include "../../../mType/environment/registry/FunctionDefinition.hpp"
#include "../../../mType/environment/registry/FunctionRegistry.hpp"
#include "../../../mType/environment/registry/MethodDefinition.hpp"
#include "../../../mType/environment/registry/builtin/BuiltinSignatures.hpp"
#include "../../../mType/errors/TypeException.hpp"
#include "../../../mType/types/TypeConversionUtils.hpp"
#include "../../../mType/vm/compiler/types/ConditionalType.hpp"
#include "../../../mType/vm/compiler/types/TypeArgumentInference.hpp"

#include <algorithm>
#include <cstddef>
#include <utility>

namespace mtype::lsp::analysis
{
    using ::types::TypeConversionUtils;
    using vm::compiler::types::ConditionalType;
    using vm::compiler::types::TypeArgumentInference;
    using vm::compiler::types::TypeValidator;

    namespace
    {
        bool mentions(const std::string& typeName, const std::string& typeParameter)
        {
            const auto names = TypeConversionUtils::typeIdentifiers(typeName);
            return std::find(names.begin(), names.end(), typeParameter) != names.end();
        }

        // The compiler may take the numbers of a literal for Int objects there.
        bool mayBeLiteral(const ast::ASTNode* argument)
        {
            return dynamic_cast<const ast::nodes::expressions::ArrayLiteralNode*>(argument) ||
                   dynamic_cast<const ast::nodes::expressions::TernaryExpNode*>(argument);
        }

        using Signature = vm::bytecode::BytecodeProgram::FunctionMetadata;

        Signature signatureOf(const runtimeTypes::global::FunctionDefinition& function)
        {
            Signature signature;
            signature.genericTypeParameters = typeParameterNames(function.getGenericTypeParameters());
            signature.returnType = typeNameOf(function.getUnifiedReturnType());
            for (const auto& [parameter, type] : function.getParameters()) {
                signature.parameterTypes.push_back(TypeConversionUtils::stripNullable(type.toString()));
            }
            return signature;
        }

        Signature signatureOf(const environment::registry::builtin::BuiltinSignature& builtin)
        {
            Signature signature;
            signature.genericTypeParameters = builtin.typeParameters;
            signature.returnType = std::string(builtin.returnType);
            for (const auto& [type, parameter] : builtin.params) signature.parameterTypes.push_back(type);
            return signature;
        }

        // What the compiler takes `argument` for. "" when its type is not
        // certain, or may be written with a `?` there.
        std::string typeOf(OperandTypes& types, const ast::ASTNode* argument)
        {
            if (types.isDeclaredNullable(argument)) return "";
            if (types.isCertain(argument) && types.isOfTypeParameter(argument)) {
                return typeNameOf(types.resolver().resolve(argument));
            }
            const auto type = types.of(argument);
            const bool isUnknown = type.type == value::ValueType::VOID || type.type == value::ValueType::NULL_TYPE;
            return isUnknown ? "" : TypeValidator::operandText(type.type, type.className);
        }
    }

    OpenTypeArguments::OpenTypeArguments(const environment::Environment& environment, const TypeHierarchy& hierarchy)
        : environment_(environment), hierarchy_(hierarchy)
    {
        collectFunctions();
        collectMethods();
    }

    void OpenTypeArguments::collectFunctions()
    {
        const auto functions = environment_.getFunctionRegistry();
        if (!functions) return;
        for (const auto& builtin : environment::registry::builtin::builtinSignatures()) {
            const std::string name(builtin.name);
            if (!builtin.typeParameters.empty() && functions->getAllFunctionOverloads(name).empty()) {
                genericFunctions_.emplace(name, signatureOf(builtin));
            }
        }
        for (const std::string& name : functions->getAllFunctionNames()) {
            const auto overloads = functions->getAllFunctionOverloads(name);
            if (overloads.size() == 1 && overloads.front() && overloads.front()->isGeneric()) {
                genericFunctions_.emplace(name, signatureOf(*overloads.front()));
            }
        }
    }

    void OpenTypeArguments::collectMethods()
    {
        const auto classes = environment_.getClassRegistry();
        if (!classes) return;
        for (const std::string& className : classes->getAllItemNames()) {
            const auto cls = classes->findClass(className);
            if (!cls) continue;
            for (const auto& [name, overloads] : cls->getInstanceMethods()) {
                const bool isGeneric = std::any_of(overloads.begin(), overloads.end(), [](const auto& method) {
                    return method && !method->getGenericTypeParameters().empty();
                });
                if (isGeneric) genericMethods_.insert(name);
            }
        }
    }

    bool OpenTypeArguments::isCandidate(const ast::nodes::functions::FunctionCallNode& call) const
    {
        return !call.hasGenericTypeArguments() && genericFunctions_.contains(call.getImportedName());
    }

    bool OpenTypeArguments::isCandidate(const ast::nodes::classes::MethodCallNode& call) const
    {
        return !call.getIsStaticCall() && !call.hasGenericTypeArguments() &&
               genericMethods_.contains(call.getMethodName());
    }

    void OpenTypeArguments::check(const ast::nodes::functions::FunctionCallNode& call, const Place& place) const
    {
        // A lambda in a variable and a method of the class are called first.
        const std::string& name = call.getFunctionName();
        if (place.scope.find(name) || !place.types.resolver().bareMethodHits(name).empty()) return;

        requireTypeArguments({"function", name, call.getArguments(), call.getLocation()},
                             genericFunctions_.at(call.getImportedName()), place);
    }

    void OpenTypeArguments::check(const ast::nodes::classes::MethodCallNode& call, const Place& place) const
    {
        const std::string& name = call.getMethodName();
        if (!place.types.isCertain(call.getObject())) return;
        const std::string receiver = place.types.resolver().resolveTypeName(call.getObject(), name);
        const auto hits = hierarchy_.methodsNamed(receiver, name, MemberScope::Instance);
        if (hits.size() != 1 || !hits.front().method || hits.front().typeParameters.empty()) return;

        const auto& method = hits.front();
        Signature signature;
        signature.genericTypeParameters = method.typeParameters;
        signature.returnType = method.returnType;
        for (const auto& [parameter, type] : method.params) {
            signature.parameterTypes.push_back(TypeConversionUtils::stripNullable(type));
        }
        // `<T> f(Box<T> box) { box.map(x); }` with a `<T> map`: two types T.
        const bool isAmbiguous = std::any_of(
            method.typeParameters.begin(), method.typeParameters.end(),
            [&receiver](const std::string& typeParameter) { return mentions(receiver, typeParameter); });
        if (!isAmbiguous) requireTypeArguments({"method", name, call.getArguments(), call.getLocation()}, signature, place);
    }

    bool OpenTypeArguments::mayBeSaidByUse(const Signature& signature, const std::vector<std::string>& argumentTypes,
                                           const Place& place) const
    {
        if (place.isStatement) return false;
        const TypeArgumentInference inference(environment_, place.types.validator());
        const auto disagree = [&](const std::vector<std::string>& types) {
            try {
                inference.fromArguments(signature, types, {});
                return false;
            } catch (const errors::TypeException&) {
                return true;
            }
        };
        auto others = argumentTypes;
        for (const std::string& typeParameter : signature.genericTypeParameters) {
            std::vector<std::string> own(argumentTypes.size());
            for (std::size_t i = 0; i < own.size(); ++i) {
                if (signature.parameterTypes[i] == typeParameter) std::swap(own[i], others[i]);
            }
            const bool hasPrimitive = std::any_of(own.begin(), own.end(), ConditionalType::isPrimitive);
            if (disagree(own) && (hasPrimitive || !mentions(signature.returnType, typeParameter))) return false;
        }
        return !disagree(others);
    }

    void OpenTypeArguments::requireTypeArguments(const Call& call, const Signature& signature,
                                                 const Place& place) const
    {
        if (signature.parameterTypes.size() != call.arguments.size()) return;
        const std::unordered_set<std::string> declared(signature.genericTypeParameters.begin(),
                                                       signature.genericTypeParameters.end());
        std::vector<std::string> argumentTypes;
        std::string unsure;  // the parameters whose argument may say more to the compiler
        for (std::size_t i = 0; i < call.arguments.size(); ++i) {
            const auto* argument = call.arguments[i].get();
            const std::string& parameter = signature.parameterTypes[i];
            const bool isSame = place.types.isSameHere(parameter, declared) &&
                                !(TypeConversionUtils::hasArraySuffix(parameter) && mayBeLiteral(argument));
            argumentTypes.push_back(isSame ? typeOf(place.types, argument) : "");
            // The compiler learns nothing from a lambda either.
            const bool isLambda = dynamic_cast<const ast::nodes::expressions::LambdaNode*>(argument);
            if (argumentTypes.back().empty() && !isLambda) unsure += parameter + " ";
        }

        TypeArgumentInference::Bindings bindings;
        try {
            bindings = TypeArgumentInference(environment_, place.types.validator())
                           .fromArguments(signature, argumentTypes, call.location);
        } catch (const errors::TypeException&) {
            if (unsure.empty() && !mayBeSaidByUse(signature, argumentTypes, place)) throw;
            return;
        }
        auto open = TypeArgumentInference::openIn(signature, bindings);
        TypeArgumentInference(environment_, place.types.validator())
            .requireShapes(signature, argumentTypes, open, call.kind, call.name, call.location);
        std::erase_if(open, [&](const std::string& typeParameter) {
            return mentions(unsure, typeParameter) ||
                   (!place.isStatement && mentions(signature.returnType, typeParameter));
        });
        if (!open.empty()) throw TypeArgumentInference::notInferred(open, call.kind, call.name, call.location);
    }
}
