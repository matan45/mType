#pragma once

#include <cstddef>
#include <optional>
#include <span>
#include <string>
#include <vector>
#include "../../bytecode/BytecodeProgram.hpp"

namespace vm::runtime::utils
{
    /// MYT-549: a compiled function found in one of the VM's programs.
    struct FunctionMatch
    {
        const bytecode::BytecodeProgram* program = nullptr;
        size_t programIndex = 0;
        const bytecode::BytecodeProgram::FunctionMetadata* function = nullptr;
        std::string name;  // the key it was found under
        // The program is one the VM resolves frames by (its loaded programs,
        // or the main program when none are registered), so the match may be
        // cached under the VM's program tag.
        bool cacheable = false;
    };

    /**
     * @brief MYT-549: finds the compiled body of a method or constructor in
     * every program the VM has loaded
     *
     * The interop entries (invokeMethod, invokeStaticMethod, createObject)
     * used to look in the main program only, so a reflective call into a
     * library said "has no bytecode", and one from a library into the main
     * program ran on the library's bytecode.
     *
     * Programs are searched in order: the loaded programs in index order
     * (index 0 is the main program); just the main program when none are
     * registered; the main program last when it is not among them. The main
     * program comes first, so a class compiled into both the main program and
     * a library (MYT-325) resolves to the main program's copy, as before.
     *
     * Each program is tried with the exact names in order. Only if no program
     * has any of them, and `staticPrefix` is not empty, the first function
     * named `staticPrefix` + "/...$static" is taken (invokeStaticMethod's
     * fallback for a method whose recorded type signature differs from the
     * compiled name, such as "array" for "string[]").
     */
    class CallTargetResolver
    {
    public:
        static std::optional<FunctionMatch> find(const bytecode::BytecodeProgram* mainProgram,
                                                 const std::vector<const bytecode::BytecodeProgram*>& loadedPrograms,
                                                 std::span<const std::string> exactNames,
                                                 const std::string& staticPrefix);

        /// Whether `functionName` is a fallback match for `staticPrefix`.
        static bool matchesStaticPrefix(const std::string& functionName, const std::string& staticPrefix);
    };
}
