#pragma once
#include "ParseException.hpp"

namespace errors
{
    /**
     * @brief `await` in code that is not async (MYT-699).
     *
     * A type of its own: the diagnostic has its own code (MT-E0008), and an
     * editor gets all of them (ParseContext::refuseAwait).
     */
    class MisplacedAwaitException : public ParseException
    {
    public:
        using ParseException::ParseException;
    };
}
