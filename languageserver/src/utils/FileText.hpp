#pragma once

#include <string>

namespace mtype::lsp::utils
{
    // Reads the file at `path` (UTF-8) byte by byte, without a byte order
    // mark, as the compiler does. False when it can't be read.
    bool readFileText(const std::string& path, std::string& text);
}
