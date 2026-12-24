#pragma once
#include <memory>
#include <string>
#include <unordered_map>
#include "../../bytecode/BytecodeProgram.hpp"

namespace environment::registry { class FunctionRegistry; }
namespace runtimeTypes::global { class FunctionDefinition; }

namespace vm::compiler::types
{
    /**
     * The signatures of the functions a program calls in a linked library, in
     * the form of its own functions' metadata. The program has none for them:
     * their calls were not checked, an int stayed an int for a float
     * parameter, and type arguments did not reach the function.
     */
    class LibraryFunctionSignatures
    {
    public:
        using FunctionMetadata = bytecode::BytecodeProgram::FunctionMetadata;

        // `resolvedName` is "f" or, with parameters, "f/int,string"; "f" also
        // finds a function that is not overloaded. nullptr when no library
        // declares it.
        const FunctionMetadata* find(const environment::registry::FunctionRegistry& functions,
                                     const std::string& resolvedName);

    private:
        std::unordered_map<const runtimeTypes::global::FunctionDefinition*, std::unique_ptr<FunctionMetadata>>
            signatures;
    };
}
