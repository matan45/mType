#include "ClassMirrors.hpp"
#include <cstddef>
#include "ReflectedValues.hpp"
#include "ReflectionContext.hpp"
#include "ReflectionErrors.hpp"
#include "TypeMirrorFactory.hpp"
#include "../../constants/StdlibContract.hpp"
#include "../../environment/Environment.hpp"
#include "../../environment/registry/ClassDefinition.hpp"
#include "../../types/TypeConversionUtils.hpp"
#include "../../types/TypeDescriptors.hpp"
#include "../../value/NativeArray.hpp"
#include "../../value/ObjectInstance.hpp"
#include "../../value/ValueObject.hpp"
#include "../../value/ValueShim.hpp"
#include "../../vm/runtime/executors/TypeExecutor.hpp"
#include "../../vm/runtime/utils/UnknownTypeArgument.hpp"
#include "../../vm/runtime/utils/UnloadedClass.hpp"

namespace reflection
{
    namespace
    {
        using EnvPtr = std::shared_ptr<environment::Environment>;
        using ClassDefPtr = std::shared_ptr<runtimeTypes::klass::ClassDefinition>;
        using Kind = ReflectionErrors::Kind;
        namespace box = constants::stdlib::box;

        // A closed generic instance resolves by its full name, as
        // Class::forName("Box<Int>") does, so both give the same mirror;
        // anything else, a "Box<*>" too, by its own definition (no name lookup:
        // a class of the same name in another program is another class).
        int64_t classHandleOf(ReflectionContext& context, const EnvPtr& env, const ClassDefPtr& classDef,
                              const std::string& fullName)
        {
            if (fullName.find('<') != std::string::npos && !vm::runtime::utils::namesUnknownArgument(fullName))
            {
                return TypeMirrorFactory::forName(context, env, fullName);
            }
            return context.getOrCreateClassHandle(classDef);
        }

        int64_t objectHandle(ReflectionContext& context, const EnvPtr& env,
                             const runtimeTypes::klass::ObjectInstance& object)
        {
            auto classDef = object.getClassDefinition();
            if (!classDef)
            {
                ReflectionErrors::raise(env, Kind::IllegalArgument, "getClass: the object has no class");
            }
            const std::string fullName =
                classDef->isGeneric() ? vm::runtime::TypeExecutor::reconstructObjectFullType(&object) : std::string();
            return classHandleOf(context, env, classDef, fullName);
        }

        int64_t valueObjectHandle(ReflectionContext& context, const EnvPtr& env,
                                  const std::shared_ptr<value::ValueObject>& object)
        {
            auto classDef = object ? object->getClassDefinition() : nullptr;
            if (!classDef)
            {
                ReflectionErrors::raise(env, Kind::IllegalArgument, "getClass: the value object has no class");
            }
            const std::string fullName =
                classDef->isGeneric() ? vm::runtime::TypeExecutor::reconstructValueObjectFullType(object) : std::string();
            return classHandleOf(context, env, classDef, fullName);
        }

        // MYT-745: the unload retired the reflection objects of the class. A
        // new one would mix it with the types of that name loaded since.
        void requireLoadedClass(const EnvPtr& env, const value::Value& v)
        {
            const auto* classDef = ReflectedValues::classOf(v);
            if (classDef && classDef->isUnloaded())
            {
                ReflectionErrors::raise(env, Kind::IllegalState,
                                        "getClass" + vm::runtime::utils::UnloadedClass::because(classDef));
            }
        }

        // A method call on a raw primitive dispatches to its box class
        // (BoxingUtils): getClass() answers that class too.
        int64_t primitiveHandle(ReflectionContext& context, const EnvPtr& env, const char* boxName,
                                const char* primitiveName)
        {
            if (auto boxClass = env->findClass(boxName))
            {
                return context.getOrCreateClassHandle(boxClass);
            }
            return TypeMirrorFactory::forName(context, env, primitiveName);
        }

        // What is known of an array type: an Object[] for "*[]", a Box[] for
        // "Box<*>[]".
        std::string knownArrayName(const std::string& arrayType)
        {
            if (!vm::runtime::utils::namesUnknownArgument(arrayType))
            {
                return arrayType;
            }
            const auto [element, dimensions] = ::types::ArrayTypeParser::parseArrayTypeName(arrayType);
            std::string name = element == vm::runtime::utils::UNKNOWN_TYPE_ARGUMENT
                                   ? "Object" : ::types::TypeConversionUtils::extractBaseTypeName(element);
            for (int i = 0; i < dimensions; ++i)
            {
                name += "[]";
            }
            return name;
        }

        const char* elementName(value::ValueType elementType)
        {
            switch (elementType)
            {
                case value::ValueType::INT: return "int";
                case value::ValueType::FLOAT: return "float";
                case value::ValueType::BOOL: return "bool";
                case value::ValueType::STRING: return "string";
                default: return "Object";
            }
        }
    }

    std::string ClassMirrors::arrayTypeName(const value::Value& array)
    {
        if (value::isNativeArray(array))
        {
            const auto& native = value::asNativeArray(array);
            const std::string& element = native->getElementTypeName();
            return knownArrayName((element.empty() ? std::string(elementName(native->getElementType())) : element) + "[]");
        }
        return vm::runtime::TypeExecutor::reconstructMultiArrayTypeName(array);  // int[][] and alike
    }

    int64_t ClassMirrors::handleOfValue(ReflectionContext& context, const EnvPtr& env, const value::Value& v)
    {
        if (value::isAnyObject(v))
        {
            const auto* object = value::asObjectInstanceRaw(v);
            if (object)
            {
                return objectHandle(context, env, *object);
            }
        }
        else if (value::isValueObject(v))
        {
            return valueObjectHandle(context, env, value::asValueObject(v));
        }
        else if (value::isInt(v))
        {
            return primitiveHandle(context, env, box::INT, "int");
        }
        else if (value::isFloat(v))
        {
            return primitiveHandle(context, env, box::FLOAT, "float");
        }
        else if (value::isBool(v))
        {
            return primitiveHandle(context, env, box::BOOL, "bool");
        }
        else if (value::isAnyString(v))
        {
            return primitiveHandle(context, env, box::STRING, "string");
        }
        else if (v.tag() == value::ValueType::ARRAY)
        {
            const std::string name = arrayTypeName(v);
            if (!name.empty())
            {
                return TypeMirrorFactory::forName(context, env, name);
            }
        }
        else if (value::isLambda(v))
        {
            return TypeMirrorFactory::handleFor(context, ::types::UnifiedType::lambdaType(), env);
        }
        else if (value::isAnyPromise(v))
        {
            // MYT-724: always the built-in type, also when the program declares
            // its own class Promise: this value is not one of those.
            return context.getOrCreatePromiseHandle(::types::UnifiedType::classType(BUILTIN_PROMISE_NAME));
        }
        ReflectionErrors::raise(env, Kind::IllegalArgument, "getClass: this value has no class");
    }

    value::Value ClassMirrors::mirrorOfValue(ReflectionContext& context, const EnvPtr& env, const value::Value& v)
    {
        requireLoadedClass(env, v);
        return context.mirrorOf(env, handleOfValue(context, env, v));
    }

    value::Value ClassMirrors::mirrorOfValue(const EnvPtr& env, const value::Value& v)
    {
        return mirrorOfValue(ReflectionContext::of(*env), env, v);
    }

    value::Value ClassMirrors::mirrorFor(const EnvPtr& env, const ::types::UnifiedTypePtr& type, const TypeScope* scope)
    {
        auto& context = ReflectionContext::of(*env);
        return context.mirrorOf(env, TypeMirrorFactory::handleFor(context, type, env, scope));
    }

    value::Value ClassMirrors::mirrorFor(const EnvPtr& env, const std::string& typeName)
    {
        auto& context = ReflectionContext::of(*env);
        return context.mirrorOf(env, TypeMirrorFactory::forName(context, env, typeName));
    }
}
