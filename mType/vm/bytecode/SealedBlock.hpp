#pragma once
#include <cstdint>
#include <iosfwd>
#include <string>
#include <string_view>

namespace vm::bytecode
{
    // A block of a .mtc or .mtcLib: its size, its checksum and its bytes. A
    // file that was cut or changed after it was written is found here, when it
    // is loaded: a changed operand may be as valid as the one before it, so no
    // check of the program itself finds every change.
    class SealedBlock
    {
    public:
        static void write(std::ostream& out, std::string_view bytes);
        // The bytes. Throws the error of BytecodeReader::damaged when the
        // stream ends too early or the checksum is another one.
        static std::string read(std::istream& in);

        static uint64_t checksum(std::string_view bytes) noexcept;
    };
}
