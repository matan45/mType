#include "NativeNames.hpp"

#include "ImplicitObjectClass.hpp"
#include "TypeHierarchy.hpp"
#include "../../../mType/constants/StdlibContract.hpp"
#include "../../../mType/environment/EnvironmentBuilder.hpp"
#include "../../../mType/environment/registry/builtin/BuiltinSignatures.hpp"

#include <unordered_set>

namespace mtype::lsp::analysis
{
    namespace
    {
        const environment::Environment& nativeEnvironment()
        {
            static const auto environment = environment::EnvironmentBuilder::createDefault();
            return *environment;
        }
    }

    bool isNativeType(const std::string& name)
    {
        return TypeHierarchy(nativeEnvironment()).isKnownType(name);
    }

    bool isLanguageType(const std::string& name)
    {
        namespace stdlib = constants::stdlib;
        static const std::unordered_set<std::string> known = {
            stdlib::box::INT, stdlib::box::FLOAT, stdlib::box::BOOL, stdlib::box::STRING,
            stdlib::reflect::CLASS, "Promise"
        };
        return known.count(name) > 0 || isNativeType(name);
    }

    bool isObjectMethod(const std::string& name)
    {
        return !TypeHierarchy(nativeEnvironment()).methodsNamed(kObjectClassName, name, MemberScope::Instance).empty();
    }

    bool isScriptHook(const std::string& name)
    {
        static const std::unordered_set<std::string> hooks = {
            "onStart", "onUpdate", "onDestroy", "onLateUpdate", "onFixedUpdate", "onEnable", "onDisable"
        };
        return hooks.count(name) > 0;
    }

    bool isNativeFunction(const std::string& name)
    {
        // The table has no function whose result depends on its arguments.
        static const std::unordered_set<std::string> others = {
            "arrayAdd", "arrayAddScalar", "arrayAverage", "arrayCopy", "arrayFill", "arrayMax", "arrayMin",
            "arrayMultiply", "arrayMultiplyScalar", "arrayReverse", "arraySubtract", "arraySum",
            "loadLibrary", "unloadLibrary"
        };
        return environment::registry::builtin::findBuiltinSignature(name) != nullptr || others.count(name) > 0;
    }
}
