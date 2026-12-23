#pragma once

#include <filesystem>
#include <string>
#include <system_error>

namespace mtype::lsp {

/**
 * The one crossing between path text and `std::filesystem::path`.
 *
 * Every path the language server holds as a `std::string` is UTF-8: URIs, JSON
 * and import strings are. `fs::path(std::string)` and `path::string()` use the
 * ANSI code page on Windows, which reads `café` as another name and throws on
 * characters outside that page, so neither is used here. A stream is opened on
 * `toPath(text)` for the same reason.
 *
 * On Windows `toUtf8` throws std::system_error for a file name that is not
 * valid Unicode (a lone surrogate).
 */
namespace PathText {

    inline std::filesystem::path toPath(const std::string& utf8)
    {
        try
        {
            return std::filesystem::path(std::u8string(utf8.begin(), utf8.end()));
        }
        catch (const std::system_error&)
        {
            // Not UTF-8 (an import in a Latin-1 source, a bad URI), which only
            // Windows rejects. It names no file: `?` is not allowed in one.
            std::string noFile = utf8;
            for (char& c : noFile)
            {
                if (static_cast<unsigned char>(c) >= 0x80) c = '?';
            }
            return std::filesystem::path(noFile);
        }
    }

    inline std::string toUtf8(const std::filesystem::path& path)
    {
        const std::u8string text = path.u8string();
        return std::string(text.begin(), text.end());
    }

    /** With `/` separators, as in an import path. */
    inline std::string toGenericUtf8(const std::filesystem::path& path)
    {
        const std::u8string text = path.generic_u8string();
        return std::string(text.begin(), text.end());
    }

} // namespace PathText
} // namespace mtype::lsp
