#include "MtcLibSerializer.hpp"
#include <cstddef>
#include <cstdint>
#include "../../vm/bytecode/BytecodeIOHelper.hpp"
#include "../../vm/bytecode/BytecodeReader.hpp"
#include "../../vm/bytecode/SealedBlock.hpp"
#include "../../constants/SecurityConstants.hpp"
#include <cstring>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <utility>

namespace project::mtclib
{
    using BytecodeIOHelper = vm::bytecode::BytecodeIOHelper;
    using BytecodeReader = vm::bytecode::BytecodeReader;
    using SealedBlock = vm::bytecode::SealedBlock;

    // === Serialize ===

    // The program is written last, as in a .mtc: it has a format version and a
    // checksum of its own.
    void MtcLibSerializer::serialize(const MtcLibProgram& lib, std::ostream& out)
    {
        writeHeader(out, lib.header);
        std::ostringstream tables;
        BytecodeIOHelper::writePrimitive(tables, lib.header.flags);
        writeMetadata(tables, lib.metadata);
        writeDependencies(tables, lib.dependencies);
        writeExports(tables, lib.exports);
        writeImports(tables, lib.imports);
        SealedBlock::write(out, std::move(tables).str());
        lib.bytecodeProgram.serialize(out);
    }

    void MtcLibSerializer::writeHeader(std::ostream& out, const MtcLibHeader& header)
    {
        out.write(header.magic, 6);
        out.write(reinterpret_cast<const char*>(&header.version), sizeof(header.version));
    }

    void MtcLibSerializer::writeMetadata(std::ostream& out, const MtcLibMetadata& metadata)
    {
        BytecodeIOHelper::writeString(out, metadata.name);
        BytecodeIOHelper::writeString(out, metadata.version);
        BytecodeIOHelper::writeString(out, metadata.mtypeVersion);
        out.write(reinterpret_cast<const char*>(&metadata.sourceHash), sizeof(metadata.sourceHash));
    }

    void MtcLibSerializer::writeDependencies(std::ostream& out, const std::vector<MtcLibDependency>& deps)
    {
        uint32_t count = static_cast<uint32_t>(deps.size());
        out.write(reinterpret_cast<const char*>(&count), sizeof(count));

        for (const auto& dep : deps) {
            BytecodeIOHelper::writeString(out, dep.name);
            BytecodeIOHelper::writeString(out, dep.versionConstraint);
            out.write(reinterpret_cast<const char*>(&dep.contentHash), sizeof(dep.contentHash));
        }
    }

    void MtcLibSerializer::writeExports(std::ostream& out, const std::vector<MtcLibExport>& exports)
    {
        uint32_t count = static_cast<uint32_t>(exports.size());
        out.write(reinterpret_cast<const char*>(&count), sizeof(count));

        for (const auto& exp : exports) {
            auto kind = static_cast<uint8_t>(exp.kind);
            out.write(reinterpret_cast<const char*>(&kind), sizeof(kind));
            BytecodeIOHelper::writeString(out, exp.name);
            BytecodeIOHelper::writeString(out, exp.signature);
            out.write(reinterpret_cast<const char*>(&exp.bytecodeOffset), sizeof(exp.bytecodeOffset));
            auto vis = static_cast<uint8_t>(exp.visibility);
            out.write(reinterpret_cast<const char*>(&vis), sizeof(vis));
        }
    }

    void MtcLibSerializer::writeImports(std::ostream& out, const std::vector<MtcLibImport>& imports)
    {
        uint32_t count = static_cast<uint32_t>(imports.size());
        out.write(reinterpret_cast<const char*>(&count), sizeof(count));

        for (const auto& imp : imports) {
            auto kind = static_cast<uint8_t>(imp.kind);
            out.write(reinterpret_cast<const char*>(&kind), sizeof(kind));
            BytecodeIOHelper::writeString(out, imp.name);
            BytecodeIOHelper::writeString(out, imp.signature);
            BytecodeIOHelper::writeString(out, imp.sourceLib);
        }
    }

    // === Deserialize ===

    MtcLibProgram MtcLibSerializer::readFile(const std::string& path)
    {
        std::ifstream file(path, std::ios::binary);
        if (!file)
        {
            throw std::runtime_error("Could not open library file: " + path);
        }
        try
        {
            MtcLibProgram library = deserialize(file);
            library.path = path;
            return library;
        }
        catch (const std::exception& e)
        {
            throw std::runtime_error("Could not load library file " + path + ": " + e.what());
        }
    }

    MtcLibProgram MtcLibSerializer::deserialize(std::istream& in)
    {
        MtcLibProgram lib;
        lib.header = readHeader(in);
        const std::string tables = SealedBlock::read(in);
        BytecodeReader reader(tables);
        lib.header.flags = reader.primitive<uint32_t>();
        lib.metadata = readMetadata(reader);
        lib.dependencies = readDependencies(reader);
        lib.exports = readExports(reader);
        lib.imports = readImports(reader);
        if (!reader.atEnd())
        {
            BytecodeReader::damaged("its tables go on after their end");
        }
        lib.bytecodeProgram = vm::bytecode::BytecodeProgram::deserialize(in);
        return lib;
    }

    MtcLibHeader MtcLibSerializer::readHeader(std::istream& in)
    {
        MtcLibHeader header;
        in.read(header.magic, sizeof(header.magic));
        if (!in || std::memcmp(header.magic, "MTCLIB", sizeof(header.magic)) != 0)
        {
            throw std::runtime_error("Invalid .mtcLib file: bad magic number");
        }

        in.read(reinterpret_cast<char*>(&header.version), sizeof(header.version));
        if (!in)
        {
            BytecodeReader::damaged("it ends too early");
        }
        if (header.version != MtcLibHeader::CURRENT_VERSION)
        {
            const bool older = header.version < MtcLibHeader::CURRENT_VERSION;
            throw std::runtime_error(
                "Library format version " + std::to_string(header.version) + " does not match the interpreter (expected " +
                std::to_string(MtcLibHeader::CURRENT_VERSION) + "). " +
                (older ? "The library was built by an older mType: build it again, or install a newer version of the package."
                       : "The library was built by a newer mType: upgrade the interpreter."));
        }
        return header;
    }

    MtcLibMetadata MtcLibSerializer::readMetadata(BytecodeReader& in)
    {
        MtcLibMetadata metadata;
        metadata.name = in.string();
        metadata.version = in.string();
        metadata.mtypeVersion = in.string();
        metadata.sourceHash = in.primitive<uint64_t>();
        return metadata;
    }

    std::vector<MtcLibDependency> MtcLibSerializer::readDependencies(BytecodeReader& in)
    {
        std::vector<MtcLibDependency> deps(in.count<uint32_t>(
            constants::security::MAX_MTCLIB_DEPENDENCIES, "dependencies", 2 * sizeof(size_t) + sizeof(uint64_t)));
        for (auto& dep : deps)
        {
            dep.name = in.string();
            dep.versionConstraint = in.string();
            dep.contentHash = in.primitive<uint64_t>();
        }
        return deps;
    }

    std::vector<MtcLibExport> MtcLibSerializer::readExports(BytecodeReader& in)
    {
        std::vector<MtcLibExport> exports(in.count<uint32_t>(
            constants::security::MAX_MTCLIB_EXPORTS, "exports", 2 * sizeof(size_t) + sizeof(uint64_t)));
        for (auto& exp : exports)
        {
            exp.kind = static_cast<SymbolKind>(in.enumeration(static_cast<uint8_t>(SymbolKind::VARIABLE), "symbol kind"));
            exp.name = in.string();
            exp.signature = in.string();
            exp.bytecodeOffset = in.primitive<uint64_t>();
            exp.visibility = static_cast<SymbolVisibility>(
                in.enumeration(static_cast<uint8_t>(SymbolVisibility::PROTECTED), "visibility"));
        }
        return exports;
    }

    std::vector<MtcLibImport> MtcLibSerializer::readImports(BytecodeReader& in)
    {
        std::vector<MtcLibImport> imports(in.count<uint32_t>(
            constants::security::MAX_MTCLIB_IMPORTS, "imports", 3 * sizeof(size_t)));
        for (auto& imp : imports)
        {
            imp.kind = static_cast<SymbolKind>(in.enumeration(static_cast<uint8_t>(SymbolKind::VARIABLE), "symbol kind"));
            imp.name = in.string();
            imp.signature = in.string();
            imp.sourceLib = in.string();
        }
        return imports;
    }
}
