#include "HostFunction.hpp"

#include <algorithm>
#include <vector>
#include "../../../environment/registry/SignatureUtils.hpp"
#include "../../../errors/RuntimeException.hpp"

namespace vm::runtime::utils
{
    using Function = bytecode::BytecodeProgram::FunctionMetadata;
    using runtimeTypes::klass::SignatureUtils;

    namespace
    {
        [[noreturn]] void refuseAmbiguousName(const std::string& name, const std::vector<const Function*>& functions)
        {
            const std::string simpleName = SignatureUtils::extractSimpleName(name);
            std::string names;
            for (const auto* function : functions)
            {
                const std::string types = SignatureUtils::generateTypeSignatureFromNames(function->parameterTypes);
                names += (names.empty() ? "'" : ", '") + SignatureUtils::buildFunctionName(simpleName, types) + "'";
            }
            throw errors::RuntimeException("Function name '" + name + "' is ambiguous: there are " + names +
                                           ". Give the parameter types with the name");
        }
    }

    const Function* HostFunction::find(const bytecode::BytecodeProgram& program, const std::string& name,
                                       size_t argCount)
    {
        if (name.find("::") != std::string::npos)
        {
            return nullptr;
        }
        const Function* otherCount = nullptr;
        std::vector<const Function*> found;
        // A host may write "f/Apple?" for "f/Apple", as for a method.
        for (const auto* function : program.findFunctionsCalled(SignatureUtils::signatureType(name)))
        {
            if (function->isNative) continue;
            if (function->parameterTypes.size() != argCount)
            {
                otherCount = function;
                continue;
            }
            // A function is there twice, as "f/int" and as "f".
            if (std::none_of(found.begin(), found.end(), [&](const Function* other) {
                    return other->parameterTypes == function->parameterTypes;
                }))
            {
                found.push_back(function);
            }
        }
        if (found.size() > 1)
        {
            refuseAmbiguousName(name, found);
        }
        if (found.empty() && otherCount)
        {
            throw errors::RuntimeException("Function '" + name + "' takes " +
                                           std::to_string(otherCount->parameterTypes.size()) +
                                           " argument(s) but got " + std::to_string(argCount));
        }
        return found.empty() ? nullptr : found.front();
    }
}
