#pragma once
#include "MtcLibFormat.hpp"
#include <iosfwd>
#include <string>
#include <vector>

namespace vm::bytecode { class BytecodeReader; }

namespace project::mtclib
{
    /**
     * Serializer/deserializer for .mtcLib binary format.
     * Produces a single self-contained binary file with embedded bytecode.
     */
    class MtcLibSerializer
    {
    public:
        static void serialize(const MtcLibProgram& lib, std::ostream& out);
        static MtcLibProgram deserialize(std::istream& in);
        // The library in a file; an error names the file.
        static MtcLibProgram readFile(const std::string& path);

    private:
        // Section writers
        static void writeHeader(std::ostream& out, const MtcLibHeader& header);
        static void writeMetadata(std::ostream& out, const MtcLibMetadata& metadata);
        static void writeDependencies(std::ostream& out, const std::vector<MtcLibDependency>& deps);
        static void writeExports(std::ostream& out, const std::vector<MtcLibExport>& exports);
        static void writeImports(std::ostream& out, const std::vector<MtcLibImport>& imports);

        // Section readers
        static MtcLibHeader readHeader(std::istream& in);
        static MtcLibMetadata readMetadata(vm::bytecode::BytecodeReader& in);
        static std::vector<MtcLibDependency> readDependencies(vm::bytecode::BytecodeReader& in);
        static std::vector<MtcLibExport> readExports(vm::bytecode::BytecodeReader& in);
        static std::vector<MtcLibImport> readImports(vm::bytecode::BytecodeReader& in);
    };
}
