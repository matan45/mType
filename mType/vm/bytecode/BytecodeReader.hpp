#pragma once
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>
#include <string_view>
#include <type_traits>
#include <vector>

namespace vm::bytecode
{
    // Reads the values of a .mtc or .mtcLib from memory (SealedBlock). Every
    // read checks that its bytes are there, and every count is checked against
    // the bytes left before anything gets its size, so a file that is not what
    // the compiler wrote ends in the error of `damaged`.
    class BytecodeReader
    {
    public:
        // The bytes must outlive the reader.
        explicit BytecodeReader(std::string_view bytes) : bytes(bytes) {}

        [[noreturn]] static void damaged(const std::string& detail);

        template <typename T>
        T primitive()
        {
            static_assert(std::is_arithmetic_v<T>);
            if constexpr (std::is_same_v<T, bool>)
            {
                return primitive<uint8_t>() != 0;  // any other byte is no bool
            }
            else
            {
                T value;
                std::memcpy(&value, take(sizeof(T)), sizeof(T));
                return value;
            }
        }

        // A byte that is the value of an enum, `last` being the highest one.
        uint8_t enumeration(uint8_t last, const char* what);
        // How many entries follow; each has at least `entryBytes` bytes.
        template <typename Written = size_t>
        size_t count(size_t max, const char* what, size_t entryBytes)
        {
            return checkedCount(static_cast<size_t>(primitive<Written>()), max, what, entryBytes);
        }

        std::string string();
        std::vector<std::string> stringVector();
        // The strings of each of at most `max` entries.
        std::vector<std::vector<std::string>> stringVectorList(size_t max);

        template <typename T>
        std::vector<T> primitiveVector()
        {
            std::vector<T> values(count(bytes.size(), "values", sizeof(T)));
            for (size_t i = 0; i < values.size(); ++i)
            {
                values[i] = primitive<T>();
            }
            return values;
        }

        // Copies `size` bytes as they are.
        void raw(void* to, size_t size);
        bool atEnd() const { return position == bytes.size(); }

    private:
        std::string_view bytes;
        size_t position = 0;

        const char* take(size_t size);
        size_t checkedCount(size_t value, size_t max, const char* what, size_t entryBytes) const;
    };
}
