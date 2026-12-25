#pragma once

#include <memory>
#include <string>

namespace environment
{
    class Environment;
}

namespace reflection
{
    /**
     * @brief MYT-541: the one bridge from a reflection failure to a typed,
     * catchable script exception
     *
     * raise() throws an errors::UserException holding an instance of the
     * kind's lib/exceptions class (NoSuchFieldException, ...), so a script
     * `catch` sees it like any thrown exception. The constructor does not
     * run: every declared field gets its default, then `message` and
     * `stackTrace` are set.
     *
     * When the script has not loaded that class the bridge falls back along
     * the kind's chain:
     *   reflective kinds: specific -> ReflectiveOperationException
     *                     -> RuntimeException -> Exception
     *   IllegalArgument / UnsupportedOperation / (MYT-557) IndexOutOfBounds /
     *   (MYT-556) IllegalState: specific -> RuntimeException -> Exception
     * and finally a plain C++ errors::RuntimeException. The message is
     * unchanged when the specific class resolves; at every fallback level it
     * is prefixed with the intended class name ("NoSuchFieldException: ...")
     * so the failure still says what it was.
     *
     * A stale id (its class was unloaded, MYT-757) is an IllegalState.
     * Invalid or forged handles, ids of another interpreter and embedding
     * misconfiguration stay plain C++ errors and do not come here.
     */
    class ReflectionErrors
    {
    public:
        enum class Kind
        {
            ClassNotFound,
            NoSuchField,
            NoSuchMethod,
            IllegalAccess,
            Instantiation,
            IllegalArgument,
            UnsupportedOperation,
            IndexOutOfBounds,  // MYT-557: Array.get / Array.set
            IllegalState       // MYT-556 / MYT-757: a mirror whose library was unloaded
        };

        [[noreturn]] static void raise(const std::shared_ptr<environment::Environment>& env,
                                       Kind kind, const std::string& message);

        [[noreturn]] static void raise(const environment::Environment& env, Kind kind, const std::string& message);

        /// The lib/exceptions class name of `kind` ("NoSuchFieldException").
        static const char* className(Kind kind);
    };
}
