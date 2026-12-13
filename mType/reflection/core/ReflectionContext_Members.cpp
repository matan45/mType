#include "ReflectionContext.hpp"
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>
#include "ReflectionErrors.hpp"
#include "../../errors/RuntimeException.hpp"

namespace reflection
{
    using Kind = ReflectionErrors::Kind;

    namespace
    {
        bool isPublic(ast::AccessModifier modifier)
        {
            return modifier == ast::AccessModifier::PUBLIC;
        }

        std::string constructorNotFound(size_t paramCount)
        {
            return "Constructor not found with " + std::to_string(paramCount) + " parameters";
        }
    }

    std::shared_ptr<runtimeTypes::klass::ClassDefinition> ReflectionContext::classForLookup(int64_t classHandle) const
    {
        if (auto classDef = getClass(classHandle))
        {
            return classDef;
        }
        if (getArrayType(classHandle))
        {
            return nullptr;
        }
        throw errors::RuntimeException("Invalid class handle");
    }

    int64_t ReflectionContext::internField(const FieldHit& hit)
    {
        const int64_t declaring = getOrCreateClassHandle(hit.owner);
        const int64_t existing = members.find(MemberKey{declaring, hit.definition.get()});
        if (existing != -1)
        {
            return existing;
        }
        const int64_t id = nextId();
        members.addField(id, FieldMirror{hit.definition, declaring, hit.name});
        handleTypeMap[id] = HandleType::FIELD;
        return id;
    }

    int64_t ReflectionContext::internMethod(const MethodHit& hit)
    {
        const int64_t declaring = getOrCreateClassHandle(hit.owner);
        const int64_t existing = members.find(MemberKey{declaring, hit.definition.get()});
        if (existing != -1)
        {
            return existing;
        }
        size_t userParamCount = hit.definition->getParameters().size();
        if (!hit.definition->isStatic() && userParamCount > 0)
        {
            --userParamCount;
        }
        const int64_t id = nextId();
        members.addMethod(id, MethodMirror{hit.definition, declaring, hit.name, userParamCount});
        handleTypeMap[id] = HandleType::METHOD;
        return id;
    }

    int64_t ReflectionContext::internConstructor(const ConstructorHit& hit)
    {
        const int64_t declaring = getOrCreateClassHandle(hit.owner);
        const int64_t existing = members.find(MemberKey{declaring, hit.definition.get()});
        if (existing != -1)
        {
            return existing;
        }
        const int64_t id = nextId();
        members.addConstructor(id, ConstructorMirror{hit.definition, declaring});
        handleTypeMap[id] = HandleType::CONSTRUCTOR;
        return id;
    }

    int64_t ReflectionContext::fieldMirror(const std::shared_ptr<environment::Environment>& env,
                                           int64_t classHandle, const std::string& name, bool declaredOnly)
    {
        auto classDef = classForLookup(classHandle);
        if (!classDef)
        {
            ReflectionErrors::raise(env, Kind::NoSuchField, "Field not found: " + name);
        }
        const int64_t cached = members.cachedField(classHandle, name, declaredOnly);
        if (cached != -1)
        {
            return cached;
        }
        auto hit = MemberLookup::findField(classDef, name, declaredOnly);
        if (!hit)
        {
            ReflectionErrors::raise(env, Kind::NoSuchField, "Field not found: " + name);
        }
        if (!declaredOnly && !isPublic(hit->definition->getAccessModifier()))
        {
            ReflectionErrors::raise(env, Kind::NoSuchField,
                                    "Field " + name + " is not public. Use getDeclaredField() instead.");
        }
        const int64_t id = internField(*hit);
        members.cacheField(classHandle, name, declaredOnly, id);
        return id;
    }

    std::vector<int64_t> ReflectionContext::fieldMirrors(int64_t classHandle, bool declaredOnly)
    {
        std::vector<int64_t> ids;
        for (const auto& hit : MemberLookup::fields(classForLookup(classHandle), declaredOnly))
        {
            ids.push_back(internField(hit));
        }
        return ids;
    }

    int64_t ReflectionContext::methodMirror(const std::shared_ptr<environment::Environment>& env,
                                            int64_t classHandle, const std::string& name,
                                            size_t paramCount, bool declaredOnly)
    {
        auto classDef = classForLookup(classHandle);
        if (!classDef)
        {
            ReflectionErrors::raise(env, Kind::NoSuchMethod, "Method not found: " + name);
        }
        const int64_t cached = members.cachedMethod(classHandle, name, paramCount, declaredOnly);
        if (cached != -1)
        {
            return cached;
        }
        auto hit = MemberLookup::findMethod(classDef, name, paramCount, declaredOnly);
        if (!hit)
        {
            ReflectionErrors::raise(env, Kind::NoSuchMethod, "Method not found: " + name);
        }
        if (!declaredOnly && !isPublic(hit->definition->getAccessModifier()))
        {
            ReflectionErrors::raise(env, Kind::NoSuchMethod,
                                    "Method " + name + " is not public. Use getDeclaredMethod() instead.");
        }
        const int64_t id = internMethod(*hit);
        members.cacheMethod(classHandle, name, paramCount, declaredOnly, id);
        return id;
    }

    std::vector<int64_t> ReflectionContext::methodMirrors(int64_t classHandle, bool declaredOnly)
    {
        std::vector<int64_t> ids;
        for (const auto& hit : MemberLookup::methods(classForLookup(classHandle), declaredOnly))
        {
            ids.push_back(internMethod(hit));
        }
        return ids;
    }

    int64_t ReflectionContext::constructorMirror(const std::shared_ptr<environment::Environment>& env,
                                                 int64_t classHandle, size_t paramCount, bool declaredOnly)
    {
        auto classDef = classForLookup(classHandle);
        if (!classDef)
        {
            ReflectionErrors::raise(env, Kind::NoSuchMethod, constructorNotFound(paramCount));
        }
        const int64_t cached = members.cachedConstructor(classHandle, paramCount, declaredOnly);
        if (cached != -1)
        {
            return cached;
        }
        auto hit = MemberLookup::findConstructor(classDef, paramCount);
        if (!hit)
        {
            ReflectionErrors::raise(env, Kind::NoSuchMethod, constructorNotFound(paramCount));
        }
        if (!declaredOnly && !isPublic(hit->definition->getAccessModifier()))
        {
            ReflectionErrors::raise(env, Kind::NoSuchMethod,
                                    "Constructor is not public. Use getDeclaredConstructor() instead.");
        }
        const int64_t id = internConstructor(*hit);
        members.cacheConstructor(classHandle, paramCount, declaredOnly, id);
        return id;
    }

    std::vector<int64_t> ReflectionContext::constructorMirrors(int64_t classHandle, bool declaredOnly)
    {
        std::vector<int64_t> ids;
        for (const auto& hit : MemberLookup::constructors(classForLookup(classHandle), declaredOnly))
        {
            ids.push_back(internConstructor(hit));
        }
        return ids;
    }
}
