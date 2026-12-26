#pragma once
#include <cstddef>

namespace services
{
    // What a .mtc that was written has.
    struct CompiledFile
    {
        size_t instructions = 0;
        size_t classes = 0;
    };
}
