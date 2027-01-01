#include "AsyncRejection.hpp"
#include <exception>
#include <memory>
#include <string>
#include <utility>
#include "ErrorLocationHelper.hpp"
#include "../../../value/ObjectInstance.hpp"
#include "../../../value/ValueShim.hpp"

namespace vm::runtime::utils
{
    namespace
    {
        value::Value rejectedPromise(value::PromiseRejection reason)
        {
            auto promise = std::make_shared<value::PromiseValue>();
            promise->reject(std::move(reason));
            return value::Value(std::move(promise));
        }
    }

    value::Value rejectedPromiseFor(const errors::UserException& e)
    {
        value::PromiseRejection reason;
        reason.exceptionValue = e.getExceptionValue();
        reason.exceptionTypeName = e.getExceptionTypeName();
        reason.message = e.getDetail();
        reason.thrownAt = e.getLocation();
        reason.engineError = e.getEngineError();
        return rejectedPromise(std::move(reason));
    }

    value::Value rejectedPromiseFor(const errors::ScriptException& error,
                                    const std::shared_ptr<environment::Environment>& environment)
    {
        value::PromiseRejection reason;
        reason.exceptionTypeName = "RuntimeException";
        reason.message = ErrorLocationHelper::plainMessage(error);
        reason.thrownAt = error.getLocation();
        reason.engineError = std::current_exception();
        if (const auto instance = ErrorLocationHelper::makeUserExceptionInstance(environment, "RuntimeException",
                                                                                 reason.message))
        {
            std::string trace = "  at " + error.getLocation().toString() + "\n";
            for (const auto& call : error.getStackTrace()) trace += call + "\n";
            value::asObject(instance->value)->setField("stackTrace", trace);
            reason.exceptionValue = instance->value;
            reason.exceptionTypeName = instance->className;
        }
        return rejectedPromise(std::move(reason));
    }
}
