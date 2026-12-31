#pragma once

namespace parser
{
    /// Whose code is being parsed, as far as `await` is concerned: it can wait
    /// where its caller gets a promise, and at the top level.
    enum class AwaitPlace
    {
        TopLevel,
        AsyncBody, ///< a function, method or lambda written with `async`
        Function,
        Method,
        Lambda,
        Constructor, ///< its body and the arguments of `: super(...)`
        FieldInitializer
    };
}
