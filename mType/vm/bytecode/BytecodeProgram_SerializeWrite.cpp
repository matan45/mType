#include "BytecodeProgram.hpp"
#include "BytecodeFormatVersion.hpp"
#include "BytecodeIOHelper.hpp"
#include "SealedBlock.hpp"
#include <sstream>
#include <iomanip>
#include <iostream>

namespace vm::bytecode
{
    namespace
    {
        // MYT-743 (v22): the names that are not the table key: an overload is
        // also stored under its bare name (registerTopLevelFunction). A flag
        // byte says which of the two follow; an empty overload name is none.
        void writeFunctionNames(std::ostream& out, const std::string& key,
                                const BytecodeProgram::FunctionMetadata& func) {
            const bool ownName = func.name != key;
            const bool overloadName = !func.mangledName.empty() && func.mangledName != key;
            BytecodeIOHelper::writePrimitive(out, static_cast<uint8_t>((ownName ? 1 : 0) | (overloadName ? 2 : 0)));
            if (ownName) BytecodeIOHelper::writeString(out, func.name);
            if (overloadName) BytecodeIOHelper::writeString(out, func.mangledName);
        }
    }

    std::string BytecodeProgram::disassemble() const {
        std::ostringstream oss;
        oss << "=== Bytecode Disassembly ===\n";
        oss << "Entry Point: " << entryPoint << "\n\n";

        oss << "=== Constant Pool ===\n";
        oss << "Integers (" << constantPool.integers.size() << "):\n";
        for (size_t i = 0; i < constantPool.integers.size(); ++i) {
            oss << "  [" << i << "] " << constantPool.integers[i] << "\n";
        }
        oss << "Floats (" << constantPool.floats.size() << "):\n";
        for (size_t i = 0; i < constantPool.floats.size(); ++i) {
            oss << "  [" << i << "] " << constantPool.floats[i] << "\n";
        }
        oss << "Strings (" << constantPool.strings.size() << "):\n";
        for (size_t i = 0; i < constantPool.strings.size(); ++i) {
            oss << "  [" << i << "] \"" << constantPool.strings[i] << "\"\n";
        }

        oss << "\n=== Functions ===\n";
        for (const auto& [name, func] : functions) {
            oss << func.name << " (offset: " << func.startOffset
                << ", locals: " << func.localCount
                << ", params: " << func.parameterCount << ")\n";
        }

        oss << "\n=== Instructions ===\n";
        for (size_t i = 0; i < instructions.size(); ++i) {
            const auto& instr = instructions[i];
            oss << std::setw(6) << std::setfill('0') << i << ": "
                << std::setw(20) << std::setfill(' ') << std::left
                << getOpCodeName(instr.opcode);

            for (size_t j = 0; j < instr.numOperands(); ++j) {
                oss << " " << instr.operandAt(j);
            }

            if (instr.flags & INSTR_FLAG_NONNULL_RECEIVER) {
                oss << " [nonnull]";
            }

            auto* loc = getSourceLocation(i);
            if (loc) {
                oss << "  ; " << loc->filename << ":" << loc->line;
            }
            oss << "\n";
        }

        return oss.str();
    }

    void BytecodeProgram::serialize(std::ostream& out) const {
        BytecodeIOHelper::writePrimitive(out, BYTECODE_MAGIC);
        BytecodeIOHelper::writePrimitive(out, BYTECODE_FORMAT_VERSION);
        std::ostringstream body;
        writeBody(body);
        SealedBlock::write(out, std::move(body).str());
    }

    // BytecodeProgram::readBody reads what this writes.
    void BytecodeProgram::writeBody(std::ostream& out) const {
        BytecodeIOHelper::writePrimitive(out, entryPoint);

        writeConstantPool(out);
        writeInstructions(out);
        writeFunctions(out);
        writeSourceLocations(out);
        writeClasses(out);
        writeInterfaces(out);
        writeGlobalExceptionTable(out);
        // MYT-108: annotation declarations (.mtc v5+).
        writeAnnotationDeclarations(out);
        // MYT-290: static-initializer function names.
        BytecodeIOHelper::writeStringVector(out, staticInitializerFunctions);
        lambdaInterfaceTable.write(out);
        // Top-level local names enable debugger variable inspection.
        BytecodeIOHelper::writeStringVector(out, topLevelLocalNames);
        BytecodeIOHelper::writeString(out, sourceFilePath);
        BytecodeIOHelper::writePrimitive(out, libraries.size());
        for (const auto& library : libraries) {
            BytecodeIOHelper::writeString(out, library.name);
            BytecodeIOHelper::writeString(out, library.version);
            BytecodeIOHelper::writePrimitive(out, library.sourceHash);
        }
    }

    void BytecodeProgram::writeConstantPool(std::ostream& out) const {
        size_t count = constantPool.integers.size();
        out.write(reinterpret_cast<const char*>(&count), sizeof(count));
        out.write(reinterpret_cast<const char*>(constantPool.integers.data()),
                 count * sizeof(int64_t));

        count = constantPool.floats.size();
        out.write(reinterpret_cast<const char*>(&count), sizeof(count));
        out.write(reinterpret_cast<const char*>(constantPool.floats.data()),
                 count * sizeof(double));

        count = constantPool.strings.size();
        out.write(reinterpret_cast<const char*>(&count), sizeof(count));
        for (const auto& str : constantPool.strings) {
            size_t len = str.size();
            out.write(reinterpret_cast<const char*>(&len), sizeof(len));
            out.write(str.data(), len);
        }
    }

    void BytecodeProgram::writeInstructions(std::ostream& out) const {
        size_t count = instructions.size();
        out.write(reinterpret_cast<const char*>(&count), sizeof(count));
        for (const auto& instr : instructions) {
            out.write(reinterpret_cast<const char*>(&instr.opcode), sizeof(instr.opcode));
            out.write(reinterpret_cast<const char*>(&instr.flags), sizeof(instr.flags));
            size_t opCount = instr.numOperands();
            out.write(reinterpret_cast<const char*>(&opCount), sizeof(opCount));
            size_t inline_n = opCount < 3 ? opCount : 3;
            if (inline_n > 0) {
                out.write(reinterpret_cast<const char*>(instr.inlineOperands),
                         inline_n * sizeof(uint64_t));
            }
            if (opCount > 3) {
                out.write(reinterpret_cast<const char*>(instr.overflow.get()),
                         (opCount - 3) * sizeof(uint64_t));
            }
        }
    }

    void BytecodeProgram::writeFunctions(std::ostream& out) const {
        // MYT-139: iterate functionIndexToName (stable insertion order) rather
        // than the functions map. Unordered map iteration is non-deterministic,
        // so re-registering in map order shuffled function indices and broke
        // CALL_FAST opcodes baking the index at compile time (e.g. renderDrawable
        // resolving to `tan` at runtime).
        size_t count = functionIndexToName.size();
        out.write(reinterpret_cast<const char*>(&count), sizeof(count));
        for (const auto& name : functionIndexToName) {
            auto it = functions.find(name);
            if (it == functions.end()) {
                throw std::runtime_error(
                    "BytecodeProgram::writeFunctions: index registered but no "
                    "metadata for function '" + name + "'");
            }
            const auto& func = it->second;
            size_t len = name.size();
            out.write(reinterpret_cast<const char*>(&len), sizeof(len));
            out.write(name.data(), len);
            writeFunctionNames(out, name, func);

            // MYT-368: instructionCount is maintained as a strict invariant
            // in memory by replaceInstructions / removeInstructions (see
            // shrinkContainingFunction). No serialize-time clamp; the
            // deserializer's range validator (readFunctions) is the on-disk
            // sanity net if a future bug ever breaks the invariant.
            out.write(reinterpret_cast<const char*>(&func.startOffset), sizeof(func.startOffset));
            out.write(reinterpret_cast<const char*>(&func.instructionCount), sizeof(func.instructionCount));
            out.write(reinterpret_cast<const char*>(&func.localCount), sizeof(func.localCount));
            out.write(reinterpret_cast<const char*>(&func.parameterCount), sizeof(func.parameterCount));
            out.write(reinterpret_cast<const char*>(&func.isStatic), sizeof(func.isStatic));
            out.write(reinterpret_cast<const char*>(&func.isNative), sizeof(func.isNative));

            len = func.returnType.size();
            out.write(reinterpret_cast<const char*>(&len), sizeof(len));
            out.write(func.returnType.data(), len);

            size_t paramCount = func.parameterNames.size();
            out.write(reinterpret_cast<const char*>(&paramCount), sizeof(paramCount));
            for (const auto& paramName : func.parameterNames) {
                len = paramName.size();
                out.write(reinterpret_cast<const char*>(&len), sizeof(len));
                out.write(paramName.data(), len);
            }

            BytecodeIOHelper::writeStringVector(out, func.localVariableNames);

            // MYT-611 (v16): a loaded function had no parameter types, so the
            // JIT typed every parameter as an int and call sites skipped
            // boxing and lambda conversion (allPrimitiveParams held vacuously).
            BytecodeIOHelper::writeStringVector(out, func.parameterTypes);
            BytecodeIOHelper::writePrimitiveVector(out, func.parameterNullable);
            BytecodeIOHelper::writePrimitive(out, func.isAsync);
            BytecodeIOHelper::writeStringVector(out, func.genericTypeParameters);
            BytecodeIOHelper::writeStringVectorList(out, func.genericTypeParameterBounds);  // MYT-752 (v23)

            const auto& exceptionTable = func.exceptionTable;
            size_t entryCount = exceptionTable.size();
            out.write(reinterpret_cast<const char*>(&entryCount), sizeof(entryCount));
            for (const auto& entry : exceptionTable.getEntries()) {
                out.write(reinterpret_cast<const char*>(&entry.startIP), sizeof(entry.startIP));
                out.write(reinterpret_cast<const char*>(&entry.endIP), sizeof(entry.endIP));
                out.write(reinterpret_cast<const char*>(&entry.catchIP), sizeof(entry.catchIP));
                out.write(reinterpret_cast<const char*>(&entry.finallyIP), sizeof(entry.finallyIP));
                out.write(reinterpret_cast<const char*>(&entry.nestingLevel), sizeof(entry.nestingLevel));
                out.write(reinterpret_cast<const char*>(&entry.catchVarSlot), sizeof(entry.catchVarSlot));

                len = entry.exceptionType.size();
                out.write(reinterpret_cast<const char*>(&len), sizeof(len));
                out.write(entry.exceptionType.data(), len);

                len = entry.catchVarName.size();
                out.write(reinterpret_cast<const char*>(&len), sizeof(len));
                out.write(entry.catchVarName.data(), len);
            }

            // MYT-110: function-level annotations + per-parameter annotations (v7+).
            writeAnnotationList(out, func.annotations);
            size_t fnParamAnnotCount = func.parameterNames.size();
            out.write(reinterpret_cast<const char*>(&fnParamAnnotCount), sizeof(fnParamAnnotCount));
            for (size_t i = 0; i < fnParamAnnotCount; ++i) {
                const std::vector<AnnotationData>& list =
                    (i < func.parameterAnnotations.size())
                    ? func.parameterAnnotations[i]
                    : std::vector<AnnotationData>{};
                writeAnnotationList(out, list);
            }
        }
    }

    void BytecodeProgram::writeSourceLocations(std::ostream& out) const {
        std::vector<std::string> filenamePool;
        std::unordered_map<std::string, uint32_t> filenameIndexMap;

        size_t count = 0;
        for (const auto& entry : sourceLocations) {
            if (!entry) {
                continue;
            }
            ++count;
            if (filenameIndexMap.find(entry->filename) == filenameIndexMap.end()) {
                filenameIndexMap[entry->filename] = static_cast<uint32_t>(filenamePool.size());
                filenamePool.push_back(entry->filename);
            }
        }

        size_t poolSize = filenamePool.size();
        out.write(reinterpret_cast<const char*>(&poolSize), sizeof(poolSize));
        for (const auto& filename : filenamePool) {
            size_t len = filename.size();
            out.write(reinterpret_cast<const char*>(&len), sizeof(len));
            out.write(filename.data(), len);
        }

        out.write(reinterpret_cast<const char*>(&count), sizeof(count));
        for (size_t offset = 0; offset < sourceLocations.size(); ++offset) {
            if (!sourceLocations[offset]) {
                continue;
            }
            const SourceLocation& loc = *sourceLocations[offset];
            out.write(reinterpret_cast<const char*>(&offset), sizeof(offset));
            out.write(reinterpret_cast<const char*>(&loc.line), sizeof(loc.line));
            out.write(reinterpret_cast<const char*>(&loc.column), sizeof(loc.column));

            uint32_t filenameIndex = filenameIndexMap[loc.filename];
            out.write(reinterpret_cast<const char*>(&filenameIndex), sizeof(filenameIndex));
        }
    }

    void BytecodeProgram::writeGlobalExceptionTable(std::ostream& out) const {
        size_t entryCount = globalExceptionTable.size();
        out.write(reinterpret_cast<const char*>(&entryCount), sizeof(entryCount));

        for (const auto& entry : globalExceptionTable.getEntries()) {
            out.write(reinterpret_cast<const char*>(&entry.startIP), sizeof(entry.startIP));
            out.write(reinterpret_cast<const char*>(&entry.endIP), sizeof(entry.endIP));
            out.write(reinterpret_cast<const char*>(&entry.catchIP), sizeof(entry.catchIP));
            out.write(reinterpret_cast<const char*>(&entry.finallyIP), sizeof(entry.finallyIP));
            out.write(reinterpret_cast<const char*>(&entry.nestingLevel), sizeof(entry.nestingLevel));
            out.write(reinterpret_cast<const char*>(&entry.catchVarSlot), sizeof(entry.catchVarSlot));

            size_t len = entry.exceptionType.size();
            out.write(reinterpret_cast<const char*>(&len), sizeof(len));
            out.write(entry.exceptionType.data(), len);

            len = entry.catchVarName.size();
            out.write(reinterpret_cast<const char*>(&len), sizeof(len));
            out.write(entry.catchVarName.data(), len);
        }
    }
}
