#pragma once
#include <memory>
#include <span>
#include <string_view>
#include "../../../value/ValueType.hpp"

namespace environment { class Environment; }
namespace runtimeTypes::klass { class ObjectInstance; }
namespace vm::bytecode { class BytecodeProgram; }
namespace vm::runtime { class VirtualMachine; }

namespace vm::runtime::utils
{
    /**
     * Native implementations of the four Object methods (toString, equals,
     * hashCode, getClass) for a class that has no bytecode for them.
     *
     * Shared by the interpreter (ObjectExecutor::invokeInstanceMethod) and the
     * JIT fallback (VirtualMachine::callMethodFromJit), so both tiers give the
     * same answer. Before MYT-570 the JIT had no fallback and threw
     * "has no bytecode" for `obj.equals(x)` on such a class.
     */
    class NativeObjectMethods
    {
    public:
        static bool isObjectMethodName(std::string_view simpleName) noexcept;

        // Returns false, leaving `out` untouched, when simpleName is not one of
        // the four Object methods.
        static bool tryInvoke(const value::Value& receiverValue,
                              const runtimeTypes::klass::ObjectInstance& instance,
                              std::string_view simpleName,
                              std::span<const value::Value> args,
                              const std::shared_ptr<environment::Environment>& environment,
                              VirtualMachine* vm,
                              const bytecode::BytecodeProgram* program,
                              value::Value& out);

        // Default Object.equals: content equality against an object argument,
        // ValueObject::equals semantics against a value-class argument.
        static bool defaultEquals(const runtimeTypes::klass::ObjectInstance& instance,
                                  std::span<const value::Value> args);
    };
}
