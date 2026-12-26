#include "ErrorLocationHelper.hpp"
#include <string_view>
#include "../../../errors/UserException.hpp"
#include "../../../errors/RuntimeException.hpp"
#include "../../../value/ObjectInstancePool.hpp"
#include "../../../value/ObjectInstance.hpp"
#include "../../../environment/registry/ClassDefinition.hpp"
#include "../../../environment/Environment.hpp"
#include "../../../environment/registry/ClassRegistry.hpp"

namespace vm::runtime::utils
{
    namespace
    {
        // Walk the user-level "typeName -> RuntimeException -> Exception"
        // fallback chain. Returns the first ClassDefinition that's actually
        // loaded in the registry, or nullptr if none are.
        std::shared_ptr<runtimeTypes::klass::ClassDefinition>
        resolveExceptionClass(const std::shared_ptr<environment::Environment>& env,
                              const std::string& typeName)
        {
            if (!env) return nullptr;
            auto registry = env->getClassRegistry();
            if (!registry) return nullptr;

            if (auto cd = registry->findClass(typeName)) return cd;
            if (typeName != "RuntimeException")
            {
                if (auto cd = registry->findClass("RuntimeException")) return cd;
            }
            if (typeName != "Exception")
            {
                if (auto cd = registry->findClass("Exception")) return cd;
            }
            return nullptr;
        }

        // A user Exception-subclass instance with `message` set. Caller has
        // already resolved `classDef` via resolveExceptionClass.
        value::Value newExceptionInstance(
            const std::shared_ptr<runtimeTypes::klass::ClassDefinition>& classDef,
            const std::string& message)
        {
            auto instance = value::ObjectInstancePool::getInstance().acquire(classDef);
            instance->setField("message", message);
            instance->setField("stackTrace", std::string{});
            return value::Value(instance);
        }

        // Construct the instance and throw it as UserException with the
        // given source location.
        [[noreturn]] void throwAsUserException(
            const std::shared_ptr<runtimeTypes::klass::ClassDefinition>& classDef,
            const std::string& message,
            const errors::SourceLocation& srcLoc)
        {
            throw errors::UserException(newExceptionInstance(classDef, message), classDef->getName(), srcLoc);
        }
    }

    std::optional<ErrorLocationHelper::ExceptionInstance> ErrorLocationHelper::makeUserExceptionInstance(
        const std::shared_ptr<environment::Environment>& env,
        const std::string& typeName,
        const std::string& message)
    {
        auto classDef = resolveExceptionClass(env, typeName);
        if (!classDef)
        {
            return std::nullopt;
        }
        return ExceptionInstance{newExceptionInstance(classDef, message), classDef->getName()};
    }

    void ErrorLocationHelper::throwUserException(
        const ExecutionContext& context,
        const std::shared_ptr<environment::Environment>& env,
        const std::string& typeName,
        const std::string& message)
    {
        throwUserExceptionAt(context.program, context.instructionPointer, env, typeName, message);
    }

    void ErrorLocationHelper::throwUserExceptionAt(
        const bytecode::BytecodeProgram* program,
        size_t instructionPointer,
        const std::shared_ptr<environment::Environment>& env,
        const std::string& typeName,
        const std::string& message)
    {
        const auto* loc = program ? program->getSourceLocation(instructionPointer) : nullptr;
        errors::SourceLocation srcLoc;
        if (loc)
        {
            srcLoc = errors::SourceLocation(loc->filename, loc->line, loc->column);
        }

        auto classDef = resolveExceptionClass(env, typeName);
        if (!classDef)
        {
            // Nothing in lib/exceptions/ is loaded — preserve the old
            // abort behaviour by falling through to a bare RuntimeException
            // with source location attached.
            if (loc)
            {
                throw errors::RuntimeException(message, srcLoc);
            }
            throw errors::RuntimeException(message);
        }
        throwAsUserException(classDef, message, srcLoc);
    }

    void ErrorLocationHelper::throwUserException(
        const std::shared_ptr<environment::Environment>& env,
        const std::string& typeName,
        const std::string& message)
    {
        auto classDef = resolveExceptionClass(env, typeName);
        if (!classDef)
        {
            throw errors::RuntimeException(message);
        }
        throwAsUserException(classDef, message, errors::SourceLocation{});
    }

    void ErrorLocationHelper::rethrowForScript(const std::shared_ptr<environment::Environment>& env,
                                               const errors::RuntimeException& error)
    {
        throwUserException(env, "RuntimeException", plainMessage(error));
    }

    std::string ErrorLocationHelper::plainMessage(const errors::ScriptException& error)
    {
        constexpr std::string_view PREFIX = "Runtime error: ";
        const std::string& message = error.getMessage();
        return message.starts_with(PREFIX) ? message.substr(PREFIX.size()) : message;
    }
}
