#pragma once
#include <cstddef>
#include <ostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace vm::bytecode
{
    /**
     * Writes strings, primitive values and lists of them to a .mtc or .mtcLib.
     * BytecodeReader reads them.
     */
    class BytecodeIOHelper
    {
    public:
        static void writeString(std::ostream& out, const std::string& str);
        static void writeStringVector(std::ostream& out, const std::vector<std::string>& vec);
        // A list of string vectors (MYT-545: the bound strings of each type
        // parameter).
        static void writeStringVectorList(std::ostream& out, const std::vector<std::vector<std::string>>& list);

        // Template for primitive types
        template<typename T>
        static void writePrimitive(std::ostream& out, const T& value) {
            out.write(reinterpret_cast<const char*>(&value), sizeof(value));

            if (!out) {
                throw std::runtime_error("Failed to write primitive value to bytecode stream");
            }
        }

        template<typename T>
        static void writePrimitiveVector(std::ostream& out, const std::vector<T>& vec) {
            size_t count = vec.size();
            writePrimitive(out, count);
            for (const auto& value : vec) {
                T primitive = static_cast<T>(value);
                writePrimitive(out, primitive);
            }
        }
    };
}
