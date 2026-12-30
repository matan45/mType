#pragma once
#include <string>
#include <vector>
#include "MtcLibFormat.hpp"
#include "MtcPathResolver.hpp"
#include "../../vm/bytecode/LibraryReference.hpp"

namespace project::mtclib
{
    /**
     * Finds the libraries a compiled program names (MYT-757).
     *
     * Of the files that have the library's name, only one of the version the
     * program was compiled with will do; the very build it was compiled with
     * comes before another build of that version, wherever it is.
     */
    class ProgramLibraries
    {
    public:
        // In the order of `needed`. Adds a line to `notes` for a library
        // that is another build. Throws when one is not there.
        static std::vector<MtcLibProgram> find(const std::vector<vm::bytecode::LibraryReference>& needed,
                                               const MtcPathResolver& places, std::vector<std::string>& notes);

        // A line for the user when `found` is another build of the version
        // that `user` ("the program") was compiled with, else empty.
        static std::string changedSince(const vm::bytecode::LibraryReference& compiledWith, const MtcLibProgram& found,
                                        const std::string& user);
    };
}
