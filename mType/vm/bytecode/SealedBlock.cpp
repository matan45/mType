#include "SealedBlock.hpp"
#include "BytecodeIOHelper.hpp"
#include "BytecodeReader.hpp"
#include <algorithm>
#include <cstddef>
#include <cstring>
#include <istream>
#include <ostream>

namespace vm::bytecode
{
    namespace
    {
        constexpr uint64_t HASH_START = 14695981039346656037ull;  // of FNV-1a
        constexpr uint64_t HASH_PRIME = 1099511628211ull;
        // The size in a damaged file can be any number: the memory grows with
        // the bytes that are there.
        constexpr uint64_t CHUNK_BYTES = uint64_t{1} << 20;

        bool readExactly(std::istream& in, char* to, size_t size)
        {
            in.read(to, static_cast<std::streamsize>(size));
            return static_cast<size_t>(in.gcount()) == size;
        }
    }

    void SealedBlock::write(std::ostream& out, std::string_view bytes)
    {
        BytecodeIOHelper::writePrimitive(out, static_cast<uint64_t>(bytes.size()));
        BytecodeIOHelper::writePrimitive(out, checksum(bytes));
        out.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
    }

    std::string SealedBlock::read(std::istream& in)
    {
        uint64_t head[2] = {};  // size, checksum
        if (!readExactly(in, reinterpret_cast<char*>(head), sizeof(head)))
        {
            BytecodeReader::damaged("it ends too early");
        }
        std::string bytes;
        while (bytes.size() < head[0])
        {
            const size_t have = bytes.size();
            const size_t wanted = static_cast<size_t>(std::min(CHUNK_BYTES, head[0] - have));
            bytes.resize(have + wanted);
            if (!readExactly(in, bytes.data() + have, wanted))
            {
                BytecodeReader::damaged("it ends too early");
            }
        }
        if (checksum(bytes) != head[1])
        {
            BytecodeReader::damaged("its checksum does not match");
        }
        return bytes;
    }

    // FNV-1a over words of 8 bytes. Each step maps different hashes to
    // different hashes, so a change within one word is always found.
    uint64_t SealedBlock::checksum(std::string_view bytes) noexcept
    {
        uint64_t hash = HASH_START ^ bytes.size();
        for (size_t at = 0; at < bytes.size(); at += sizeof(uint64_t))
        {
            uint64_t word = 0;
            std::memcpy(&word, bytes.data() + at, std::min(sizeof(word), bytes.size() - at));
            hash = (hash ^ word) * HASH_PRIME;
        }
        return hash;
    }
}
