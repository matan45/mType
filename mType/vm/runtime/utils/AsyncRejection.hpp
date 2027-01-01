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
    // the exception value, its type name, its message and where it was thrown.
    // Shared by the interpreter loops and compiled code.
    value::Value rejectedPromiseFor(const errors::UserException& e);

    // The same for an error that scripts cannot catch: a RuntimeException with
    // the error's message, its place and the calls as the stack trace
    // (MYT-743). Without that class, with the text alone.
    value::Value rejectedPromiseFor(const errors::ScriptException& error,
                                    const std::shared_ptr<environment::Environment>& environment);
}
