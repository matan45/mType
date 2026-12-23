#pragma once
#include <memory>
#include <string>
#include <vector>
#include "MtcLibFormat.hpp"
#include "../../environment/Environment.hpp"

namespace project::mtclib
{
    /**
     * MYT-718: libraries repeat declarations, such as the standard library
     * classes they bundle. The environment has one definition of each, which
     * belongs to the program that was loaded first. When that library is
     * unloaded, the definitions another loaded program declares too must stay.
     */
    class SharedDefinitions
    {
    public:
        using Libraries = std::vector<std::unique_ptr<MtcLibProgram>>;

        // Makes each class and interface of the library `leaving` that the main
        // program (may be null) or another of `libraries` declares too that
        // program's own, so that an unload leaves it alone.
        static void handOver(const std::string& leaving, const vm::bytecode::BytecodeProgram* mainProgram,
                             const Libraries& libraries, environment::Environment& environment);

        // Removes the functions of `leaving`; the next library that has one of
        // the names gets it.
        static void replaceFunctions(const std::string& leaving, const Libraries& libraries,
                                     const std::shared_ptr<environment::Environment>& environment);
    };
}
