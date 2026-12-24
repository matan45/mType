#include "ClassAnnotations.hpp"
#include <cstddef>
#include <unordered_set>
#include "ReflectionContext.hpp"
#include "../ReflectionTypeMirror.hpp"
#include "../../ast/nodes/annotations/AnnotationNode.hpp"
#include "../../constants/SecurityConstants.hpp"
#include "../../environment/Environment.hpp"
#include "../../environment/registry/AnnotationDefinition.hpp"
#include "../../environment/registry/ClassDefinition.hpp"

namespace reflection
{
    namespace
    {
        using constants::security::MAX_INHERITANCE_DEPTH;

        bool isInherited(const std::shared_ptr<environment::Environment>& env, const std::string& name)
        {
            auto registry = env ? env->getAnnotationRegistry() : nullptr;
            auto definition = registry ? registry->findAnnotation(name) : nullptr;
            return definition && definition->hasMetaAnnotation("Inherited");
        }
    }

    std::vector<OwnedAnnotation> ClassAnnotations::collect(ReflectionContext& context,
                                                           const std::shared_ptr<environment::Environment>& env,
                                                           int64_t classHandle, bool declaredOnly)
    {
        std::vector<OwnedAnnotation> result;
        auto classDef = context.getClass(classHandle);
        if (!classDef)
        {
            // MYT-544: an interface (or another kind) has only its own.
            for (const auto& annotation : type_mirror::annotations(context, classHandle))
            {
                if (annotation) result.push_back({annotation, classHandle});
            }
            return result;
        }
        std::unordered_set<std::string> seen;
        for (const auto& annotation : classDef->getAnnotations())
        {
            if (!annotation) continue;
            result.push_back({annotation, classHandle});
            seen.insert(annotation->getName());
        }
        if (declaredOnly) return result;
        auto ancestor = classDef->getParentClass();
        for (size_t depth = 0; ancestor && depth < MAX_INHERITANCE_DEPTH; ++depth, ancestor = ancestor->getParentClass())
        {
            int64_t owner = 0;
            for (const auto& annotation : ancestor->getAnnotations())
            {
                if (!annotation || seen.count(annotation->getName()) || !isInherited(env, annotation->getName()))
                {
                    continue;
                }
                if (owner == 0) owner = context.getOrCreateClassHandle(ancestor);
                result.push_back({annotation, owner});
                seen.insert(annotation->getName());
            }
        }
        return result;
    }

    bool ClassAnnotations::carries(const std::shared_ptr<environment::Environment>& env,
                                   const runtimeTypes::klass::ClassDefinition& classDef, const std::string& name)
    {
        if (classDef.hasAnnotation(name)) return true;
        if (!isInherited(env, name)) return false;
        auto ancestor = classDef.getParentClass();
        for (size_t depth = 0; ancestor && depth < MAX_INHERITANCE_DEPTH; ++depth, ancestor = ancestor->getParentClass())
        {
            if (ancestor->hasAnnotation(name)) return true;
        }
        return false;
    }

    std::optional<OwnedAnnotation> ClassAnnotations::find(ReflectionContext& context,
                                                          const std::shared_ptr<environment::Environment>& env,
                                                          int64_t classHandle, const std::string& name,
                                                          bool declaredOnly)
    {
        for (auto& owned : collect(context, env, classHandle, declaredOnly))
        {
            if (owned.annotation->getName() == name) return owned;
        }
        return std::nullopt;
    }
}
