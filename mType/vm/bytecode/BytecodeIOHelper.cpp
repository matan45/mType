#include "BytecodeIOHelper.hpp"
#include <cstddef>
#include <ostream>

namespace vm::bytecode
{
    void BytecodeIOHelper::writeString(std::ostream& out, const std::string& str) {
        size_t len = str.size();
        out.write(reinterpret_cast<const char*>(&len), sizeof(len));

        if (!out) {
            throw std::runtime_error("Failed to write string length to bytecode stream");
        }

        if (len > 0) {
            out.write(str.data(), len);

            if (!out) {
                throw std::runtime_error("Failed to write string data to bytecode stream");
            }
        }
    }

    void BytecodeIOHelper::writeStringVector(std::ostream& out, const std::vector<std::string>& vec) {
        size_t count = vec.size();
        out.write(reinterpret_cast<const char*>(&count), sizeof(count));

        if (!out) {
            throw std::runtime_error("Failed to write vector count to bytecode stream");
        }

        for (const auto& str : vec) {
            writeString(out, str);  // Will throw if write fails
        }
    }

    void BytecodeIOHelper::writeStringVectorList(std::ostream& out,
                                                 const std::vector<std::vector<std::string>>& list) {
        writePrimitive(out, list.size());
        for (const auto& vec : list) {
            writeStringVector(out, vec);
        }
    }
}
