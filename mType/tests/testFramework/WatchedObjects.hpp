#pragma once

#include <memory>
#include <vector>

namespace runtimeTypes::klass { class ObjectInstance; }
namespace services { class ScriptInterpreter; }

namespace tests::testFramework
{
    // Objects a script hands to the host function __native__h_watch(object).
    // __native__h_alive() returns how many of them still exist and forgets
    // them. The watcher has to live as long as the scripts that call these.
    class WatchedObjects
    {
    public:
        explicit WatchedObjects(services::ScriptInterpreter& interp);
        WatchedObjects(const WatchedObjects&) = delete;
        WatchedObjects& operator=(const WatchedObjects&) = delete;

    private:
        std::vector<std::weak_ptr<runtimeTypes::klass::ObjectInstance>> objects;
    };
}
