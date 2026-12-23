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
        // The entry of `name`, plain or with the builtin prefix.
        template <typename Functions>
        auto findEntry(const Functions& functions, const std::string& name)
        {
            constexpr std::string_view prefix = constants::call::BUILTIN_PREFIX;
            const auto it = functions.find(name);
            return it == functions.end() && name.compare(0, prefix.size(), prefix) == 0
                ? functions.find(name.substr(prefix.size())) : it;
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
        const auto it = findEntry(nativeFunctions, name);
        return (it != nativeFunctions.end()) ? it->second : NativeFunction{nullptr, nullptr};
    }

    bool NativeRegistry::hasNativeFunction(const std::string& name) const
    {
        return findEntry(nativeFunctions, name) != nativeFunctions.end();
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
