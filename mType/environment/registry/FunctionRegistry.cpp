#include "FunctionRegistry.hpp"
#include <cstddef>
#include <algorithm>

namespace environment::registry
{
    std::string FunctionRegistry::getComponentName() const
    {
        return "FunctionRegistry";
    }

    void FunctionRegistry::registerFunction(const std::string& name, std::shared_ptr<FunctionDefinition> functionDefinition)
    {
        // Support overloading - append to vector of overloads
        // Single source of truth: functionOverloads is the only storage
        functionOverloads[name].push_back(functionDefinition);
    }

    void FunctionRegistry::removeOverload(const std::string& name, const FunctionDefinition& libraryFunction)
    {
        const auto it = functionOverloads.find(name);
        if (it == functionOverloads.end()) return;
        std::erase_if(it->second, [&libraryFunction](const auto& overload) { return overload.get() == &libraryFunction; });
        if (it->second.empty()) functionOverloads.erase(it);
    }

    void FunctionRegistry::removeLibraryFunctions(const std::string& library)
    {
        std::erase_if(functionOverloads, [&library](auto& entry) {
            std::erase_if(entry.second, [&library](const auto& overload) {
                return overload && overload->getLibrary() == library;
            });
            return entry.second.empty();
        });
    }

    std::shared_ptr<FunctionDefinition> FunctionRegistry::findFunction(const std::string& name) const
    {
        // Return first overload for backward compatibility
        auto it = functionOverloads.find(name);
        if (it != functionOverloads.end() && !it->second.empty()) {
            return it->second[0];
        }
        return nullptr;
    }

    bool FunctionRegistry::hasFunction(const std::string& name) const
    {
        return functionOverloads.find(name) != functionOverloads.end();
    }

    // NEW: Overload-specific method implementations
    std::vector<std::shared_ptr<FunctionDefinition>> FunctionRegistry::getAllFunctionOverloads(const std::string& name) const
    {
        auto it = functionOverloads.find(name);
        if (it != functionOverloads.end()) {
            return it->second;
        }
        return {};
    }

    std::vector<std::string> FunctionRegistry::getAllFunctionNames() const
    {
        std::vector<std::string> names;
        names.reserve(functionOverloads.size());
        for (const auto& [name, _] : functionOverloads) {
            names.push_back(name);
        }
        std::sort(names.begin(), names.end());
        return names;
    }

    std::shared_ptr<FunctionDefinition> FunctionRegistry::findFunctionBySignature(
        const std::string& name,
        const std::vector<std::pair<std::string, value::ParameterType>>& parameters) const
    {
        auto it = functionOverloads.find(name);
        if (it == functionOverloads.end()) {
            return nullptr;
        }

        // Search all overloads for exact signature match
        for (const auto& func : it->second) {
            if (!func) continue;

            const auto& funcParams = func->getParametersWithTypes();
            if (funcParams.size() != parameters.size()) {
                continue;
            }

            // Check if all parameter types match
            bool allMatch = true;
            for (size_t i = 0; i < parameters.size(); ++i) {
                if (!(funcParams[i].second == parameters[i].second)) {
                    allMatch = false;
                    break;
                }
            }

            if (allMatch) {
                return func;
            }
        }

        return nullptr;
    }

    std::shared_ptr<FunctionDefinition> FunctionRegistry::findFunctionByTypeSignature(
        const std::string& name,
        const std::string& typeSignature) const
    {
        auto it = functionOverloads.find(name);
        if (it == functionOverloads.end()) {
            return nullptr;
        }

        // Search all overloads for matching type signature
        for (const auto& func : it->second) {
            if (!func) continue;

            // Generate signature for this function and compare
            std::string funcSig;
            const auto& params = func->getParametersWithTypes();
            for (size_t i = 0; i < params.size(); ++i) {
                if (i > 0) funcSig += ",";
                funcSig += params[i].second.toString();
            }

            if (funcSig == typeSignature) {
                return func;
            }
        }

        return nullptr;
    }

    bool FunctionRegistry::removeFunction(const std::string& name)
    {
        auto it = functionOverloads.find(name);
        if (it == functionOverloads.end()) {
            return false;
        }
        functionOverloads.erase(it);
        return true;
    }

    void FunctionRegistry::clearAllFunctions()
    {
        functionOverloads.clear();
    }

    std::shared_ptr<FunctionDefinition> FunctionRegistry::findFunctionByArgCount(
        const std::string& name,
        size_t argCount) const
    {
        auto it = functionOverloads.find(name);
        if (it == functionOverloads.end()) {
            return nullptr;
        }

        // Search all overloads for matching parameter count
        for (const auto& func : it->second) {
            if (func && func->getParameters().size() == argCount) {
                return func;
            }
        }

        return nullptr;
    }
}
