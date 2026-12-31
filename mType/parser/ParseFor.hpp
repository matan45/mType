#pragma once

namespace parser
{
    /// What a file is parsed for.
    enum class ParseFor
    {
        /// To compile it. The names it imports under an alias
        /// (`import { Int as Number } from ...`) stand for the imported
        /// symbol in the AST; an `await` in code that is not async is an error.
        Engine,
        /// To show it (the language server). The AST keeps the aliases, and
        /// Parser::getMisplacedAwaits() lists those awaits.
        Editor
    };
}
