#pragma once
#include <cstdint>
#include <string_view>
#include "../token/Token.hpp"

namespace parser
{
    /**
     * MYT-737: a number for a stretch of source text, the same for the same
     * tokens: white space, comments, line ends and places are not in it. (A
     * string literal over several lines has its line ends in its value.)
     *
     * It is stored in .mtc and .mtcLib files and compared with that of another
     * compiler run: another way to compute it needs a new format version.
     */
    class TokenFingerprint
    {
    public:
        void add(const token::Token& token) noexcept;

        // An identifier, read as `name`.
        void addName(std::string_view name) noexcept;

        // Never 0, which stands for a text that is not known.
        [[nodiscard]] uint64_t value() const noexcept { return hash == 0 ? 1 : hash; }

    private:
        void addText(uint8_t kind, std::string_view text) noexcept;
        void addNumber(uint8_t kind, uint64_t bits) noexcept;
        void mix(uint64_t bits) noexcept { hash = (hash ^ bits) * 1099511628211ull; }

        uint64_t hash = 14695981039346656037ull; // FNV-1a
    };
}
