#include "NativeCallbacks.hpp"
#include <algorithm>
#include <utility>
#include "ExecutionContext.hpp"
#include "../../bytecode/BytecodeProgram.hpp"
#include "../../../environment/registry/ClassDefinition.hpp"
#include "../../../value/ObjectInstance.hpp"
#include "../../../value/ValueShim.hpp"

namespace vm::runtime
{
    namespace
    {
        bool goesInto(const value::Value& callback, const bytecode::BytecodeProgram& program,
                      const std::string& library)
        {
            if (value::isLambda(callback))
            {
                const auto lambda = value::asLambda(callback);
                return lambda && lambda->definingProgramId == program.id();
            }
            const auto* object = value::isObject(callback) ? value::asObjectInstanceRaw(callback) : nullptr;
            const auto definition = object ? object->getClassDefinition() : nullptr;
            return definition && definition->getOrigin().library == library;
        }
    }

    std::shared_ptr<const value::Value> NativeCallbacks::keep(value::Value callback)
    {
        std::erase_if(callbacks, [](const auto& watched) { return watched.expired(); });
        auto kept = std::make_shared<value::Value>(std::move(callback));
        callbacks.push_back(kept);
        return kept;
    }

    bool NativeCallbacks::anyInto(const bytecode::BytecodeProgram& program, const std::string& library) const
    {
        return std::any_of(callbacks.begin(), callbacks.end(), [&](const auto& watched) {
            const auto callback = watched.lock();
            return callback && goesInto(*callback, program, library);
        });
    }

    void NativeCallbacks::dropInto(const bytecode::BytecodeProgram& program, const std::string& library)
    {
        for (const auto& watched : callbacks)
        {
            const auto callback = watched.lock();
            if (callback && goesInto(*callback, program, library)) *callback = std::monostate{};
        }
    }
}
