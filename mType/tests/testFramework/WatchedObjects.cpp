#include "WatchedObjects.hpp"

#include <cstdint>
#include <span>
#include <variant>
#include "../../environment/Environment.hpp"
#include "../../environment/registry/NativeRegistry.hpp"
#include "../../services/ScriptInterpreter.hpp"
#include "../../value/ObjectInstance.hpp"
#include "../../value/ValueShim.hpp"

namespace tests::testFramework
{
    namespace
    {
        using Objects = std::vector<std::weak_ptr<runtimeTypes::klass::ObjectInstance>>;

        value::Value watch(void* userData, environment::NativeContext&, std::span<const value::Value> arguments)
        {
            static_cast<Objects*>(userData)->push_back(value::asObject(arguments[0]));
            return std::monostate{};
        }

        value::Value countAlive(void* userData, environment::NativeContext&, std::span<const value::Value>)
        {
            auto& objects = *static_cast<Objects*>(userData);
            int64_t alive = 0;
            for (const auto& object : objects) alive += object.expired() ? 0 : 1;
            objects.clear();
            return value::Value(alive);
        }
    }

    WatchedObjects::WatchedObjects(services::ScriptInterpreter& interp)
    {
        const auto natives = interp.getEnvironment()->getNativeRegistry();
        natives->registerNativeFunction("__native__h_watch", {&objects, watch});
        natives->registerNativeFunction("__native__h_alive", {&objects, countAlive});
    }
}
