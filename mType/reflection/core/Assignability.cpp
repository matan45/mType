#include "Assignability.hpp"
#include <optional>
#include "ReflectionContext.hpp"
#include "TypeMirrorFactory.hpp"
#include "../../environment/Environment.hpp"
#include "../../errors/RuntimeException.hpp"
#include "../../value/ValueShim.hpp"
#include "../../vm/runtime/executors/TypeExecutor.hpp"
#include "../../vm/runtime/utils/RuntimeSubtypeChecker.hpp"

namespace reflection
{
    namespace
    {
        // Bounds of bounds of ... a type parameter: deep enough for any
        // declared chain, finite for a malformed one.
        constexpr int MAX_BOUND_DEPTH = 32;

        std::optional<TypeMirrorKind> kindOf(ReflectionContext& context, int64_t handle)
        {
            if (const TypeMirrorRecord* record = context.typeMirror(handle))
            {
                return record->kind;
            }
            if (!context.getClass(handle))
            {
                throw errors::RuntimeException("Invalid class handle");
            }
            return std::nullopt;  // a class
        }

        bool isObjectClass(ReflectionContext& context, int64_t handle)
        {
            auto classDef = context.getClass(handle);
            return classDef && classDef->getName() == "Object" && !context.isClosedHandle(handle);
        }

        bool assignable(ReflectionContext& context, int64_t target, int64_t source,
                        const std::shared_ptr<environment::Environment>& env, int depth)
        {
            if (target == source) return true;
            const auto targetKind = kindOf(context, target);
            const auto sourceKind = kindOf(context, source);
            if (targetKind == TypeMirrorKind::TypeParameter || depth > MAX_BOUND_DEPTH) return false;
            if (sourceKind == TypeMirrorKind::TypeParameter)
            {
                if (isObjectClass(context, target)) return true;
                for (int64_t bound : TypeMirrorFactory::boundsOf(context, source, env))
                {
                    if (assignable(context, target, bound, env, depth + 1)) return true;
                }
                return false;
            }
            if (targetKind == TypeMirrorKind::Primitive || sourceKind == TypeMirrorKind::Primitive) return false;
            // MYT-653: the built-in Promise is a final Object subtype. The
            // open Promise accepts every closed one; closed ones are invariant.
            if (sourceKind == TypeMirrorKind::Promise)
            {
                if (isObjectClass(context, target)) return true;
                return targetKind == TypeMirrorKind::Promise && context.typeMirror(target)->openHandle == target &&
                       context.typeMirror(source)->openHandle == target;
            }
            if (targetKind == TypeMirrorKind::Promise) return false;
            if (sourceKind == TypeMirrorKind::Array) return isObjectClass(context, target);
            if (targetKind == TypeMirrorKind::Array) return false;
            if (sourceKind == TypeMirrorKind::Interface && isObjectClass(context, target)) return true;
            return vm::runtime::utils::RuntimeSubtypeChecker::isSubtype(
                context.canonicalClassName(source), context.canonicalClassName(target), env.get());
        }

        bool instance(ReflectionContext& context, int64_t target, const value::Value& value,
                      const std::shared_ptr<environment::Environment>& env, int depth)
        {
            if (value::isVoid(value) || value::isNullType(value) || depth > MAX_BOUND_DEPTH) return false;
            const auto targetKind = kindOf(context, target);
            // MYT-653: a promise records no T at run time, so every Promise
            // mirror, open or closed, accepts one.
            if (targetKind == TypeMirrorKind::Promise)
            {
                return value::isPromise(value) || value::isPromiseInt(value);
            }
            if (targetKind == TypeMirrorKind::TypeParameter)
            {
                for (int64_t bound : TypeMirrorFactory::boundsOf(context, target, env))
                {
                    if (instance(context, bound, value, env, depth + 1)) return true;
                }
                return false;
            }
            return vm::runtime::TypeExecutor::checkInstanceOfByName(value, context.canonicalClassName(target), env);
        }
    }

    bool Assignability::isAssignableFrom(ReflectionContext& context, int64_t target, int64_t source,
                                         const std::shared_ptr<environment::Environment>& env)
    {
        return assignable(context, target, source, env, 0);
    }

    bool Assignability::isInstance(ReflectionContext& context, int64_t target, const value::Value& value,
                                   const std::shared_ptr<environment::Environment>& env)
    {
        return instance(context, target, value, env, 0);
    }
}
