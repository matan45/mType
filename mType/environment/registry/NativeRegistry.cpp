#include "NativeRegistry.hpp"
#include <cstddef>
#include "builtin/BuiltinNatives.hpp"
#include "../../constants/CallConstants.hpp"
#include <algorithm>
#include <string_view>

namespace environment::registry
{
    namespace
    {
        std::string withoutBuiltinPrefix(const std::string& name)
        {
            constexpr std::string_view prefix = constants::call::BUILTIN_PREFIX;
            return name.compare(0, prefix.size(), prefix) == 0 ? name.substr(prefix.size()) : name;
        }
    }

    NativeRegistry::NativeRegistry() = default;
    NativeRegistry::~NativeRegistry() = default;

    void NativeRegistry::initialize()
    {
        builtin::registerAll(*this, methodCallHandler);
    }

    void NativeRegistry::cleanup()
    {
        nativeFunctions.clear();
    }

    std::string NativeRegistry::getComponentName() const
    {
        return "NativeRegistry";
    }

    void NativeRegistry::registerNativeFunction(const std::string& name, NativeFunction function)
    {
        nativeFunctions[name] = function;
    }

    bool NativeRegistry::unregisterNativeFunction(const std::string& name)
    {
        return nativeFunctions.erase(name) > 0;
    }

    NativeFunction NativeRegistry::findNativeFunction(const std::string& name) const
    {
        auto it = nativeFunctions.find(withoutBuiltinPrefix(name));
        return (it != nativeFunctions.end()) ? it->second : NativeFunction{nullptr, nullptr};
    }

    bool NativeRegistry::hasNativeFunction(const std::string& name) const
    {
        return nativeFunctions.find(withoutBuiltinPrefix(name)) != nativeFunctions.end();
    }

    std::vector<std::string> NativeRegistry::getAllNativeFunctionNames() const
    {
        std::vector<std::string> names;
        names.reserve(nativeFunctions.size());
        for (const auto& [name, _] : nativeFunctions)
        {
            names.push_back(name);
        }
        std::sort(names.begin(), names.end());
        return names;
    }

    size_t NativeRegistry::getNativeFunctionCount() const
    {
        return nativeFunctions.size();
    }

    void NativeRegistry::setMethodCallHandler(MethodCallHandler handler)
    {
        methodCallHandler = handler;
    }
}
