#pragma once
#include <exception>
#include <memory>
#include "../../../errors/UserException.hpp"
#include "../../../value/PromiseValue.hpp"
#include "../../../value/ValueType.hpp"

namespace environment { class Environment; }

namespace vm::runtime::utils
{
    // The rejected promise an async function returns when `e` leaves its body:
    // the exception value and type name, with "Type: message" as the text.
    // Shared by the interpreter loops and compiled code.
    value::Value rejectedPromiseFor(const errors::UserException& e);

    // Rejects `promise`, which stands for an async body native code started,
    // with a run-time error of that body: a RuntimeException with the error's
    // message, its place and the calls as the stack trace (MYT-743). Without
    // that class, or for another kind of failure, with the text alone.
    void rejectWithError(value::PromiseValue& promise, const std::shared_ptr<environment::Environment>& environment,
                         const std::exception& error);
}
