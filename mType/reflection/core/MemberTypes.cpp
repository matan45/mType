#include "MemberTypes.hpp"
#include <cstddef>
#include <utility>
#include "ReflectionContext.hpp"
#include "../../environment/registry/SignatureUtils.hpp"
#include "../../errors/RuntimeException.hpp"
#include "../../types/RecordedType.hpp"
#include "../../types/TypeConversionUtils.hpp"

namespace reflection
{
    namespace
    {
        using ::types::UnifiedType;
        using TypePtr = MemberTypes::TypePtr;
        constexpr int MAX_ERASURE_DEPTH = 16;

        TypePtr fromValueType(value::ValueType type)
        {
            switch (type)
            {
            case value::ValueType::INT:
            case value::ValueType::FLOAT:
            case value::ValueType::BOOL:
            case value::ValueType::STRING:
                return UnifiedType::primitive(type);
            case value::ValueType::VOID: return UnifiedType::voidType();
            case value::ValueType::LAMBDA: return UnifiedType::lambdaType();
            case value::ValueType::ARRAY: return UnifiedType::arrayOf(UnifiedType::classType("Object"));
            default: return UnifiedType::classType("Object");
            }
        }

        // A recorded spelling ("Box?", "int[]", "Map<K, V>") read as a type.
        TypePtr fromSpelling(const std::string& spelling, value::ValueType fallback)
        {
            auto type = ::types::RecordedType::unifiedType(spelling);
            return type ? type : fromValueType(fallback);
        }

        TypePtr fromParameterType(const value::ParameterType& param)
        {
            if (param.isArray()) return fromSpelling(param.getArrayTypeName(), value::ValueType::ARRAY);
            if (param.className) return fromSpelling(*param.className, value::ValueType::OBJECT);
            if (param.interfaceName) return fromSpelling(*param.interfaceName, value::ValueType::OBJECT);
            return fromValueType(param.basicType);
        }

        bool spelledNullable(const std::optional<std::string>& spelling)
        {
            return spelling && !spelling->empty() && spelling->back() == '?';
        }

        bool isReference(const TypePtr& type)
        {
            return type && !type->isPrimitive() && !type->isVoid();
        }

        // The type parameter `name` declares in `scope` (the method's first).
        const ast::GenericTypeParameter* findParameter(ReflectionContext& context, const std::string& name,
                                                       const TypeScope& scope)
        {
            auto search = [&](const std::vector<ast::GenericTypeParameter>& params) -> const ast::GenericTypeParameter* {
                for (const auto& param : params)
                {
                    if (param.name == name) return &param;
                }
                return nullptr;
            };
            if (scope.method)
            {
                if (const auto* found = search(scope.method->getGenericTypeParameters())) return found;
            }
            if (auto classDef = context.getClass(scope.ownerHandle)) return search(classDef->getGenericParameters());
            if (auto iface = context.getInterface(scope.ownerHandle)) return search(iface->getGenericParameters());
            return nullptr;
        }

        bool isBareName(const TypePtr& type)
        {
            return type && !type->isParameterized() && (type->isGenericParameter() || type->isClass());
        }

        bool isMethodParameter(const std::string& name, const TypeScope& scope)
        {
            if (!scope.method) return false;
            for (const auto& param : scope.method->getGenericTypeParameters())
            {
                if (param.name == name) return true;
            }
            return false;
        }

        // MYT-558: `type` with the view's type arguments put in for the
        // class's type parameters, in one pass (an argument is never
        // substituted again, so {T: T} and {T: List<T>} are safe).
        TypePtr substitute(const TypePtr& type, const TypeScope& scope)
        {
            if (!type) return type;
            if (type->isArray()) return UnifiedType::arrayOf(substitute(type->getElementType(), scope));
            if (auto bound = MemberTypes::argumentOf(type, scope)) return bound;
            if (!type->isParameterized()) return type;
            std::vector<TypePtr> arguments;
            for (const auto& argument : type->getTypeArguments())
            {
                arguments.push_back(substitute(argument, scope));
            }
            return UnifiedType::classType(type->getName(), std::move(arguments));
        }

        bool mentionsParameter(ReflectionContext& context, const TypePtr& type, const TypeScope& scope)
        {
            if (!type) return false;
            if (type->isArray()) return mentionsParameter(context, type->getElementType(), scope);
            if (isBareName(type)) return findParameter(context, type->getName(), scope) != nullptr;
            for (const auto& argument : type->getTypeArguments())
            {
                if (mentionsParameter(context, argument, scope)) return true;
            }
            return false;
        }

        // D2: type parameters by their first bound's raw type (Object when
        // unbounded), parameterized types that mention one by their raw base.
        TypePtr erase(ReflectionContext& context, const TypePtr& type, const TypeScope& scope, int depth)
        {
            if (type->isArray()) return UnifiedType::arrayOf(erase(context, type->getElementType(), scope, depth));
            if (isBareName(type))
            {
                const auto* param = findParameter(context, type->getName(), scope);
                if (!param) return type;
                if (param->constraints.empty() || depth > MAX_ERASURE_DEPTH) return UnifiedType::classType("Object");
                const std::string bound =
                    ::types::TypeConversionUtils::extractBaseTypeName(param->constraints.front());
                return erase(context, UnifiedType::classType(bound), scope, depth + 1);
            }
            return mentionsParameter(context, type, scope) ? UnifiedType::classType(type->getName()) : type;
        }
    }

    TypePtr MemberTypes::fieldType(const runtimeTypes::klass::FieldDefinition& field)
    {
        auto type = field.getUnifiedType();
        return type ? type : fromValueType(field.getType());
    }

    bool MemberTypes::fieldNullable(const runtimeTypes::klass::FieldDefinition& field)
    {
        switch (field.getDeclaredNullability())
        {
        case runtimeTypes::klass::FieldNullability::Nullable: return true;
        case runtimeTypes::klass::FieldNullability::NonNull: return false;
        default: return isReference(fieldType(field));
        }
    }

    TypePtr MemberTypes::returnType(const runtimeTypes::klass::MethodDefinition& method)
    {
        auto type = method.getUnifiedReturnType();
        return type ? type : fromValueType(method.getReturnType());
    }

    std::vector<TypePtr> MemberTypes::parameterTypes(const runtimeTypes::klass::MethodDefinition& method)
    {
        std::vector<TypePtr> types;
        const auto& params = method.getParameters();
        const size_t skip = (!method.isStatic() && !params.empty()) ? 1 : 0;
        const auto& unified = method.getUnifiedParameters();
        for (size_t i = skip; i < params.size(); ++i)
        {
            const size_t index = i - skip;
            const bool known = unified.size() == params.size() - skip && unified[index].second;
            types.push_back(known ? unified[index].second : fromParameterType(params[i].second));
        }
        return types;
    }

    std::vector<bool> MemberTypes::parameterNullable(const runtimeTypes::klass::MethodDefinition& method)
    {
        std::vector<bool> nullable;
        const size_t count = parameterTypes(method).size();
        for (size_t i = 0; i < count; ++i)
        {
            nullable.push_back(method.isParameterNullable(i));
        }
        return nullable;
    }

    std::vector<TypePtr> MemberTypes::parameterTypes(const runtimeTypes::klass::ConstructorDefinition& ctor)
    {
        std::vector<TypePtr> types;
        for (const auto& [name, param] : ctor.getParametersWithTypes())
        {
            types.push_back(fromParameterType(param));
        }
        return types;
    }

    std::vector<bool> MemberTypes::parameterNullable(const runtimeTypes::klass::ConstructorDefinition& ctor)
    {
        // Source keeps the flag; a loaded record keeps the `?` in the spelling.
        std::vector<bool> nullable;
        for (const auto& [name, param] : ctor.getParametersWithTypes())
        {
            nullable.push_back(param.nullable || spelledNullable(param.className) ||
                               spelledNullable(param.interfaceName) || spelledNullable(param.arrayElementTypeName));
        }
        return nullable;
    }

    std::string MemberTypes::nameOf(const TypePtr& type)
    {
        if (!type) return "Object";
        if (type->isLambda()) return "lambda";
        return ::types::TypeConversionUtils::stripNullable(type->toCanonicalString());
    }

    TypePtr MemberTypes::argumentOf(const TypePtr& type, const TypeScope& scope)
    {
        if (!scope.arguments || !isBareName(type) || isMethodParameter(type->getName(), scope)) return nullptr;
        auto it = scope.arguments->find(type->getName());
        return it != scope.arguments->end() ? it->second : nullptr;
    }

    int64_t MemberTypes::handleOf(ReflectionContext& context, const TypePtr& type,
                                  const std::shared_ptr<environment::Environment>& env, const TypeScope& scope)
    {
        // MYT-558: a class type parameter bound by the declaring view (T of
        // Box<Int>) is its argument; a composite is substituted first.
        if (auto bound = argumentOf(type, scope))
        {
            return TypeMirrorFactory::handleFor(context, bound, env);
        }
        if (isBareName(type) && findParameter(context, type->getName(), scope))
        {
            return TypeMirrorFactory::typeParameterIn(context, type->getName(), scope);
        }
        const TypePtr viewed = scope.arguments ? substitute(type, scope) : type;
        const TypePtr resolved = mentionsParameter(context, viewed, scope) ? erase(context, viewed, scope, 0) : viewed;
        return TypeMirrorFactory::handleFor(context, resolved, env);
    }

    int64_t MemberTypes::supertypeHandle(ReflectionContext& context, const std::string& spelling, int64_t ownerHandle,
                                         const std::shared_ptr<environment::Environment>& env,
                                         const TypeScope::Arguments* arguments)
    {
        auto type = ::types::RecordedType::unifiedType(spelling);
        if (!type) throw errors::RuntimeException("Unreadable supertype: " + spelling);
        TypeScope scope;
        scope.ownerHandle = ownerHandle;
        scope.arguments = (arguments && !arguments->empty()) ? arguments : nullptr;
        return handleOf(context, type, env, scope);
    }

    bool MemberTypes::isTypeParameter(ReflectionContext& context, const TypePtr& type, const TypeScope& scope)
    {
        return isBareName(type) && findParameter(context, type->getName(), scope) != nullptr;
    }

    std::string MemberTypes::erasedName(ReflectionContext& context, const TypePtr& type, const TypeScope& scope)
    {
        if (!type) return "Object";
        if (type->isArray())
        {
            // An `Animal?[]` is an `Animal[]` at run time.
            return mentionsParameter(context, type, scope)
                ? std::string("Object") : runtimeTypes::klass::SignatureUtils::signatureType(nameOf(type));
        }
        const TypePtr erased = mentionsParameter(context, type, scope) ? erase(context, type, scope, 0) : type;
        if (erased->isParameterized())
        {
            return ::types::TypeConversionUtils::stripNullable(erased->getName());
        }
        return nameOf(erased);
    }

    int64_t MemberTypes::erasedHandleOf(ReflectionContext& context, const TypePtr& type,
                                        const std::shared_ptr<environment::Environment>& env, const TypeScope& scope)
    {
        TypePtr erased = mentionsParameter(context, type, scope) ? erase(context, type, scope, 0) : type;
        if (!erased->isArray() && erased->isParameterized())
        {
            erased = UnifiedType::classType(erased->getName());
        }
        return TypeMirrorFactory::handleFor(context, erased, env);
    }
}
