#include "ArithmeticExecutor.hpp"
#include "../utils/GenericArithmetic.hpp"
#include "../utils/ValueConcat.hpp"
#include "../VmToStringInvoker.hpp"
#include <cstddef>
#include <cstdint>
#include <optional>
#include "../../../value/StringPool.hpp"

namespace vm::runtime
{
    // MYT-319: hot dispatch handlers live in ArithmeticExecutor.hpp. Only
    // performBinaryOp and handleStringBuild stay here: they run rare paths
    // (generic arithmetic, string concat). MYT-611: the formatter they share
    // with the JIT is utils::ValueConcat.

    void ArithmeticExecutor::handleStringBuild(size_t count) {
        // Collect all segments from the stack (they are in reverse order)
        std::vector<value::Value> segments(count);
        for (size_t i = count; i > 0; --i) {
            segments[i - 1] = context.stackManager->pop();
        }

        // Pre-calculate total size estimate for reservation
        std::string result;
        result.reserve(count * 8); // rough estimate

        std::optional<VmToStringInvoker> invoker;  // MYT-612: a declared toString() is called
        if (vm) invoker.emplace(*vm);
        for (const auto& seg : segments) {
            result += utils::ValueConcat::toString(seg, invoker ? &*invoker : nullptr);
        }

        auto& pool = value::StringPool::getInstance();
        context.stackManager->push(pool.intern(std::move(result)));
    }

    value::Value ArithmeticExecutor::performBinaryOp(const value::Value& left, const value::Value& right, bytecode::OpCode op) {
        using OpCode = bytecode::OpCode;
        using GenericArithmetic = utils::GenericArithmetic;

        // MYT-609: numbers are computed by the core the JIT shares
        // (GenericArithmetic): boxes unwrapped, ints wrapping, and an int
        // never combined with a float at run time.
        GenericArithmetic::Op arithmeticOp;
        bool isArithmetic = true;
        switch (op) {
            case OpCode::ADD: arithmeticOp = GenericArithmetic::Op::Add; break;
            case OpCode::SUB: arithmeticOp = GenericArithmetic::Op::Sub; break;
            case OpCode::MUL: arithmeticOp = GenericArithmetic::Op::Mul; break;
            case OpCode::DIV: arithmeticOp = GenericArithmetic::Op::Div; break;
            case OpCode::MOD: arithmeticOp = GenericArithmetic::Op::Mod; break;
            default: arithmeticOp = GenericArithmetic::Op::Add; isArithmetic = false; break;
        }
        if (isArithmetic) {
            value::Value result;
            std::string error;
            switch (GenericArithmetic::apply(arithmeticOp, left, right, result, error)) {
                case GenericArithmetic::Outcome::Done:
                    return result;
                case GenericArithmetic::Outcome::Error:
                    utils::ErrorLocationHelper::throwRuntimeError(context, error);
                    break;
                case GenericArithmetic::Outcome::NotNumbers:
                    break;
            }
        }

        // MYT-611: string concatenation by the rule and formatter the JIT
        // shares (utils::ValueConcat).
        if (op == OpCode::ADD && utils::ValueConcat::concatenates(left, right)) {
            auto& pool = value::StringPool::getInstance();
            std::optional<VmToStringInvoker> invoker;  // MYT-612: a declared toString() is called
            if (vm) invoker.emplace(*vm);
            const VmToStringInvoker* calls = invoker ? &*invoker : nullptr;
            return pool.intern(utils::ValueConcat::toString(left, calls) + utils::ValueConcat::toString(right, calls));
        }

        throw errors::RuntimeException("Invalid binary operation");
    }
}
