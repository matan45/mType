#pragma once
#include "../../../errors/UserException.hpp"
#include "../../../value/ValueType.hpp"

namespace vm::runtime::utils
{
    // The rejected promise an async function returns when `e` leaves its body:
    // the exception value and type name, with "Type: message" as the text.
    // Shared by the interpreter loops and compiled code.
    value::Value rejectedPromiseFor(const errors::UserException& e);
}
