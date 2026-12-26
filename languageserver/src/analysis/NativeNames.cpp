#include "NativeNames.hpp"

#include "TypeHierarchy.hpp"
#include "../../../mType/environment/EnvironmentBuilder.hpp"
#include "../../../mType/environment/registry/builtin/BuiltinSignatures.hpp"

#include <unordered_set>

namespace mtype::lsp::analysis
{
    bool isNativeType(const std::string& name)
    {
        static const auto environment = environment::EnvironmentBuilder::createDefault();
        return TypeHierarchy(*environment).isKnownType(name);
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
