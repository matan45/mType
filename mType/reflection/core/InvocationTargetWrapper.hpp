#pragma once

#include <exception>
#include <memory>
#include <optional>
#include <utility>
#include "../../errors/UserException.hpp"
#include "../../value/ValueType.hpp"

namespace environment
{
    class Environment;
}

namespace reflection
{
    /**
     * @brief MYT-552: wraps what a reflectively invoked method or constructor
     * throws in an InvocationTargetException, as Java and C# do
     *
     * call() runs one call into the VM (the target itself, after every
     * reflective check). A script exception the target throws (a
     * UserException: anything a script `catch` can see) leaves as an
     * InvocationTargetException whose `cause` is the thrown object, whose
     * message is "<CauseType>: <cause's message>" (D3: a nested
     * InvocationTargetException's message is reused, so it does not grow)
     * and whose stack trace and source location are the cause's.
     *
     * Not wrapped: errors of the reflective call itself (they are raised
     * before call()), engine errors no script can catch (not UserException),
     * an async target's rejection (its Promise carries the original), and
     * everything when InvocationTargetException is not loaded (a script that
     * calls the natives without lib/reflect) — then the original propagates.
     *
     * The wrapper is thrown after the catch block, never inside it: a user
     * exception rethrown from a catch block at every level of a deep
     * reflective recursion overflows the native stack (MYT-642).
     */
    class InvocationTargetWrapper
    {
    public:
        template <class Call>
        static value::Value call(const std::shared_ptr<environment::Environment>& env, Call&& target)
        {
            std::optional<errors::UserException> thrown;
            std::exception_ptr original;
            try
            {
                return std::forward<Call>(target)();
            }
            catch (errors::UserException& e)
            {
                thrown.emplace(e);
                original = std::current_exception();
            }
            if (auto wrapper = wrap(env, *thrown))
            {
                throw std::move(*wrapper);
            }
            std::rethrow_exception(original);
        }

        /// The InvocationTargetException for `original`; nullopt when the
        /// class is not loaded or the thrown value is not an object.
        static std::optional<errors::UserException> wrap(const std::shared_ptr<environment::Environment>& env,
                                                         const errors::UserException& original);
    };
}
