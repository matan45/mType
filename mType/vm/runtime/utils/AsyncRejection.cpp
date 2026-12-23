#include "AsyncRejection.hpp"
#include <exception>
#include <memory>
#include <string>
#include "../../../value/ObjectInstance.hpp"
#include "../../../value/PromiseValue.hpp"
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
        promise->rejectWithException(e.getExceptionValue(), e.getExceptionTypeName(), text);
        return value::Value(std::move(promise));
    }
}
