#include "AsyncRejection.hpp"
#include <exception>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include "ErrorLocationHelper.hpp"
#include "../../../value/ObjectInstance.hpp"
#include "../../../value/ValueShim.hpp"

namespace vm::runtime::utils
{
    namespace
    {
        bool appendTextField(const runtimeTypes::klass::ObjectInstance& instance,
                             const char* field, std::string& text)
        {
            try
            {
                const value::Value message = instance.getFieldValue(field);
                // MYT-317: SSO-aware error-message extraction.
                if (value::isAnyString(message))
                {
                    text += ": ";
                    text += value::asStringView(message);
                }
                return true;
            }
            catch (const std::exception&)
            {
                return false;  // the class has no such field
            }
        }

        // errors::RuntimeException puts it before its message.
        std::string withoutPrefix(const std::string& message)
        {
            constexpr std::string_view PREFIX = "Runtime error: ";
            return message.rfind(PREFIX, 0) == 0 ? message.substr(PREFIX.size()) : message;
        }
    }

    value::Value rejectedPromiseFor(const errors::UserException& e)
    {
        std::string text = e.getExceptionTypeName();
        if (value::isObject(e.getExceptionValue()))
        {
            if (const auto& instance = value::asObject(e.getExceptionValue()))
            {
                if (!appendTextField(*instance, "msg", text)) appendTextField(*instance, "message", text);
            }
        }
        auto promise = std::make_shared<value::PromiseValue>();
        promise->rejectWithException(e.getExceptionValue(), e.getExceptionTypeName(), text, e.getLocation());
        return value::Value(std::move(promise));
    }

    void rejectWithError(value::PromiseValue& promise, const std::shared_ptr<environment::Environment>& environment,
                         const std::exception& error)
    {
        const auto* raised = dynamic_cast<const errors::ScriptException*>(&error);
        const auto instance = raised
            ? ErrorLocationHelper::makeUserExceptionInstance(environment, "RuntimeException",
                                                             withoutPrefix(raised->getMessage()))
            : std::nullopt;
        if (!instance)
        {
            promise.reject(error.what());
            return;
        }
        std::string trace = "  at " + raised->getLocation().toString() + "\n";
        for (const auto& call : raised->getStackTrace()) trace += call + "\n";
        value::asObject(instance->value)->setField("stackTrace", trace);
        promise.rejectWithException(instance->value, instance->className, error.what(), raised->getLocation());
    }
}
