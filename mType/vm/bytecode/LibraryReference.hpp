#pragma once

#include <cstdint>
#include <string>

namespace vm::bytecode
{
    /**
     * A library a compiled program needs (MYT-757): its name and the build of
     * it the program was compiled with. Never a path: whoever runs the program
     * looks the name up in the places it trusts.
     */
    struct LibraryReference
    {
        std::string name;
        std::string version;
        uint64_t sourceHash = 0;  // MtcLibMetadata::sourceHash
    };
}
