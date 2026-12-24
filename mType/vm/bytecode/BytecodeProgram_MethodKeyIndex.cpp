#include "BytecodeProgram.hpp"
#include <string_view>

// MYT-650: the method-key index behind MethodResolver's prefix fallback.
//
// A call whose qualified name has no exact function falls back to the first
// function named "Class::method" or "Class::method/<signature>". That used to
// be a scan of every function, on every such call, and nothing cached the
// answer. A native Object method (hashCode, toString, equals of a class that
// declares none) never has a function, so each call scanned the whole program
// and every loaded library: its cost grew with the size of the program, in
// both tiers.
//
// The index maps the key to the entry the scan found first. It is built by
// walking `functions` in the same iteration order and keeping the first entry
// of each key, and only an insertion (registerFunction) can change that order,
// so it answers exactly as the scan did.

namespace vm::bytecode
{
    const BytecodeProgram::FunctionEntry* BytecodeProgram::findFunctionByMethodKey(
        std::string_view methodKey) const
    {
        if (methodKeyIndexOwner != this)
        {
            rebuildMethodKeyIndex();
        }
        const auto found = functionsByMethodKey.find(methodKey);
        return found == functionsByMethodKey.end() ? nullptr : found->second;
    }

    std::vector<const BytecodeProgram::FunctionMetadata*> BytecodeProgram::findFunctionsCalled(
        const std::string& callName) const
    {
        std::vector<const FunctionMetadata*> called;
        const auto candidates = functionIndicesByCallName.find(callName.substr(0, callName.find('/')));
        if (candidates == functionIndicesByCallName.end())
        {
            return called;
        }
        const std::string prefix = callName + "/";
        for (const size_t index : candidates->second)
        {
            const std::string& name = functionIndexToName[index];
            if (name == callName || name.starts_with(prefix))
            {
                called.push_back(&functions.at(name));
            }
        }
        return called;
    }

    void BytecodeProgram::rebuildMethodKeyIndex() const
    {
        // The views and pointers are into `functions` of the program that
        // built them: a copied or moved program builds its own.
        functionsByMethodKey.clear();
        for (const auto& entry : functions)
        {
            const std::string_view name = entry.first;
            if (name.find("::") == std::string_view::npos)
            {
                continue;  // a top-level function is never asked for by method key
            }
            // The key is the name up to its signature: "Shape::area/int" -> "Shape::area".
            functionsByMethodKey.try_emplace(name.substr(0, name.find('/')), &entry);
        }
        methodKeyIndexOwner = this;
        ++methodKeyIndexBuilds;
    }
}
