#pragma once

#include <string>
#include <sstream>
#include <filesystem>

namespace mtype::lsp {

/**
 * Shared URI/path utility functions for the language server.
 */
namespace UriUtils {

    /**
     * Percent-decode a URI component (e.g., %20 -> space, %3A -> :).
     *
     * A `+` stays a `+`. File URIs aren't form-encoded, and Java's
     * `Path.toUri` leaves `+` raw, so turning it into a space pointed
     * `a+b.mt` at a file that doesn't exist (MYT-426).
     */
    inline std::string urlDecode(const std::string& str)
    {
        std::string result;
        result.reserve(str.size());

        for (size_t i = 0; i < str.size(); ++i)
        {
            if (str[i] == '%' && i + 2 < str.size())
            {
                int value;
                std::istringstream iss(str.substr(i + 1, 2));
                if (iss >> std::hex >> value)
                {
                    result += static_cast<char>(value);
                    i += 2;
                }
                else
                {
                    result += str[i];
                }
            }
            else
            {
                result += str[i];
            }
        }

        return result;
    }

    /**
     * Convert a file:// URI to a filesystem path, as UTF-8 text (PathText.hpp).
     * Handles URL decoding and Windows drive letter prefix.
     *
     * Strip only `file://` (7 chars), not `file:///` (8): on POSIX the
     * third `/` is the leading slash of the path itself, so eating it
     * yielded relative-looking paths. On Windows the URI is
     * `file:///C:/...`; after the 7-char strip the leading `/` lands in
     * front of the drive letter and the Windows branch below removes it.
     */
    inline std::string uriToFilePath(const std::string& uri)
    {
        std::string path = uri;
        const std::string filePrefix = "file://";

        if (path.find(filePrefix) == 0)
        {
            path = path.substr(filePrefix.length());
            path = urlDecode(path);

            // On Windows, convert /C:/path to C:/path
            if (path.length() >= 3 && path[0] == '/' && path[2] == ':')
            {
                path = path.substr(1);
            }
        }

        return path;
    }

    /**
     * Convert a filesystem path to a `file://` URI. Used by the
     * diagnostic converter when a secondary span references a file
     * outside the document the LSP is currently publishing diagnostics
     * for. Best-effort: encodes the characters that would silently
     * break URI parsing (`#` truncates to a fragment, `?` to a query
     * string, `%` is itself the escape introducer, and `[` / `]` are
     * reserved for the host component) plus spaces and every byte of a
     * non-ASCII character, as the editors do. Other URI-reserved
     * characters aren't filename-legal on Windows so they're skipped.
     * Normalises Windows backslashes to forward slashes.
     */
    inline std::string filePathToUri(const std::string& path)
    {
        if (path.empty())
        {
            return "";
        }
        std::string normalized;
        normalized.reserve(path.size());
        for (char c : path)
        {
            normalized.push_back(c == '\\' ? '/' : c);
        }
        std::string encoded;
        encoded.reserve(normalized.size());
        auto appendHex = [&encoded](unsigned char c) {
            static const char* kHex = "0123456789ABCDEF";
            encoded.push_back('%');
            encoded.push_back(kHex[(c >> 4) & 0xF]);
            encoded.push_back(kHex[c & 0xF]);
        };
        for (char c : normalized)
        {
            switch (c)
            {
                case ' ':
                case '#':
                case '?':
                case '%':
                case '[':
                case ']':
                    appendHex(static_cast<unsigned char>(c));
                    break;
                default:
                    if (static_cast<unsigned char>(c) >= 0x80) appendHex(static_cast<unsigned char>(c));
                    else encoded.push_back(c);
                    break;
            }
        }
        // file:///C:/foo  on Windows;  file:///home/x/foo  on POSIX
        if (!encoded.empty() && encoded.front() == '/')
        {
            return "file://" + encoded;
        }
        return "file:///" + encoded;
    }

    /**
     * The one spelling the workspace index keys a file by: the URI rebuilt
     * from its path. Clients spell the same file differently — VS Code
     * sends `file:///c%3A/...` while the workspace scan derives
     * `file:///c:/...` from the path — so every add and every drop goes
     * through this form, or a reindex leaves a duplicate behind
     * (MYT-426 / MYT-432). The drive letter keeps the case it was given.
     */
    inline std::string canonicalFileUri(const std::string& uri)
    {
        return filePathToUri(uriToFilePath(uri));
    }

} // namespace UriUtils
} // namespace mtype::lsp
