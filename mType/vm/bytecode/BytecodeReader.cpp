#include "BytecodeReader.hpp"
#include <stdexcept>

namespace vm::bytecode
{
    void BytecodeReader::damaged(const std::string& detail)
    {
        throw std::runtime_error("The compiled file is damaged or incomplete: " + detail + ". Compile it again.");
    }

    const char* BytecodeReader::take(size_t size)
    {
        if (size > bytes.size() - position)
        {
            damaged("it ends too early");
        }
        const char* at = bytes.data() + position;
        position += size;
        return at;
    }

    void BytecodeReader::raw(void* to, size_t size)
    {
        const char* from = take(size);
        if (size > 0)
        {
            std::memcpy(to, from, size);
        }
    }

    uint8_t BytecodeReader::enumeration(uint8_t last, const char* what)
    {
        const uint8_t value = primitive<uint8_t>();
        if (value > last)
        {
            damaged("it has no " + std::string(what) + " " + std::to_string(value));
        }
        return value;
    }

    size_t BytecodeReader::checkedCount(size_t value, size_t max, const char* what, size_t entryBytes) const
    {
        if (value > max || value > (bytes.size() - position) / entryBytes)
        {
            damaged("it cannot have " + std::to_string(value) + " " + what);
        }
        return value;
    }

    std::string BytecodeReader::string()
    {
        const size_t size = primitive<size_t>();
        return std::string(take(size), size);
    }

    std::vector<std::string> BytecodeReader::stringVector()
    {
        std::vector<std::string> values(count(bytes.size(), "strings", sizeof(size_t)));
        for (auto& value : values)
        {
            value = string();
        }
        return values;
    }

    std::vector<std::vector<std::string>> BytecodeReader::stringVectorList(size_t max)
    {
        std::vector<std::vector<std::string>> lists(count(max, "lists", sizeof(size_t)));
        for (auto& list : lists)
        {
            list = stringVector();
        }
        return lists;
    }
}
