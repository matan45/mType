#pragma once
#include <memory>
#include <string>
#include <vector>
#include "../../../value/ValueType.hpp"

namespace vm::bytecode
{
    class BytecodeProgram;
}

namespace vm::runtime
{
    // Script callbacks a native keeps to call later (a server's handlers).
    // The native owns each one; this list only watches, so that a library is
    // not unloaded while a native can still call its code.
    class NativeCallbacks
    {
    public:
        std::shared_ptr<const value::Value> keep(value::Value callback);

        // Whether a kept callback is a lambda created by `program`, or an
        // object of a class of `library`.
        bool anyInto(const bytecode::BytecodeProgram& program, const std::string& library) const;

        // Makes those null, which their natives do not call.
        void dropInto(const bytecode::BytecodeProgram& program, const std::string& library);

    private:
        std::vector<std::weak_ptr<value::Value>> callbacks;
    };
}
