#include "InvocationTargetWrapper.hpp"
#include <string>
#include "DefaultedInstance.hpp"
#include "../../environment/Environment.hpp"
#include "../../environment/registry/ClassDefinition.hpp"
#include "../../value/ObjectInstance.hpp"
#include "../../value/ValueShim.hpp"

namespace reflection
{
    namespace
    {
        // Pinned only here and in lib/exceptions/InvocationTargetException.mt.
        constexpr const char* INVOCATION_TARGET = "InvocationTargetException";
        constexpr const char* CAUSE_FIELD = "cause";

        // D3: "IllegalStateException: bad state" (the type alone when the
        // message is empty); a nested wrapper's message as it is.
        std::string messageFor(const errors::UserException& original)
        {
            const std::string& type = original.getExceptionTypeName();
            const std::string message = errors::UserException::messageOf(original.getExceptionValue());
            if (type == INVOCATION_TARGET)
            {
                return message;
            }
            return message.empty() ? type : type + ": " + message;
        }

        std::string stackTraceOf(const value::Value& thrown)
        {
            value::Value trace = value::asObject(thrown)->getFieldValue("stackTrace");
            return value::isAnyString(trace) ? std::string(value::asStringView(trace)) : std::string();
        }
    }

    std::optional<errors::UserException> InvocationTargetWrapper::wrap(
        const std::shared_ptr<environment::Environment>& env, const errors::UserException& original)
    {
        const value::Value& thrown = original.getExceptionValue();
        if (!env || !value::isObject(thrown) || !value::asObject(thrown))
        {
            return std::nullopt;
        }
        auto classDef = env->findClass(INVOCATION_TARGET);
        if (!classDef)
        {
            return std::nullopt;
        }
        auto instance = DefaultedInstance::create(classDef);
        instance->setField("message", messageFor(original));
        instance->setField("stackTrace", stackTraceOf(thrown));
        instance->setField(CAUSE_FIELD, thrown);
        // It references a script object (the cause): tracked like any object.
        instance->registerWithGC();

        errors::UserException wrapper(value::Value(instance), classDef->getName(), original.getLocation());
        // UserException keeps its own trace beside ScriptException's: copy both.
        wrapper.setStackTrace(original.getStackTrace());
        static_cast<errors::ScriptException&>(wrapper).setStackTrace(
            static_cast<const errors::ScriptException&>(original).getStackTrace());
        return wrapper;
    }
}
