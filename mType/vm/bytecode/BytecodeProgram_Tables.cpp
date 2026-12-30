#include "BytecodeProgram.hpp"
#include <stdexcept>
#include "../../environment/registry/SignatureUtils.hpp"

namespace vm::bytecode
{
    BytecodeProgram::ConstantPool& BytecodeProgram::getConstantPool() {
        return constantPool;
    }

    const BytecodeProgram::ConstantPool& BytecodeProgram::getConstantPool() const {
        return constantPool;
    }

    std::string BytecodeProgram::nextLambdaName() {
        std::string name;
        do {
            name = "__lambda_" + std::to_string(nextLambdaIndex++);
        } while (functions.find(name) != functions.end());
        return name;
    }

    void BytecodeProgram::registerTopLevelFunction(const std::string& name, const FunctionMetadata& metadata) {
        const auto* holder = getFunction(name);
        const bool heldByNoParameterOverload =
            holder && !holder->isNative && holder->parameterCount == 0 && metadata.parameterCount > 0;
        if (!heldByNoParameterOverload) {
            registerFunction(name, metadata);
        }
        registerFunction(metadata.mangledName, metadata);
    }

    void BytecodeProgram::registerFunction(const std::string& name, const FunctionMetadata& metadata) {
        functions[name] = metadata;
        invalidateFunctionRanges();

        // allPrimitiveParams is computed once at registration: the listed types
        // never need convertLambdaArgumentsToInterfaces or auto-boxing at call sites.
        {
            auto& stored = functions[name];
            bool allPrim = true;
            for (const auto& t : stored.parameterTypes)
            {
                if (t != "int" && t != "float" && t != "bool" && t != "string"
                    && t != "void")
                {
                    allPrim = false;
                    break;
                }
            }
            stored.allPrimitiveParams = allPrim;
        }

        if (functionNameToIndex.find(name) == functionNameToIndex.end()) {
            size_t idx = functionIndexToName.size();
            functionIndexToName.push_back(name);
            functionNameToIndex[name] = idx;
            functionIndicesByCallName[name.substr(0, name.find('/'))].push_back(idx);
        }

        // MYT-197: intern the name into the frame-name interner and backfill
        // its metadata pointer. std::unordered_map does not invalidate
        // pointers to values on rehash, so &functions[name] stays stable
        // for the program's lifetime.
        FunctionNameHandle handle = internFrameName(name);
        frameNameToMeta[handle.id] = &functions[name];
    }

    std::vector<const BytecodeProgram::FunctionMetadata*> BytecodeProgram::findFunctionsCalled(
        const std::string& callName) const
    {
        std::vector<const FunctionMetadata*> called;
        const auto candidates = functionIndicesByCallName.find(callName.substr(0, callName.find('/')));
        if (candidates == functionIndicesByCallName.end())
        {
            return called;
        }
        const std::string prefix = callName + "/";
        for (const size_t index : candidates->second)
        {
            const std::string& name = functionIndexToName[index];
            if (name == callName || name.starts_with(prefix))
            {
                called.push_back(&functions.at(name));
            }
        }
        return called;
    }

    const BytecodeProgram::FunctionMetadata* BytecodeProgram::findFunctionIgnoringNullability(
        const std::string& name) const
    {
        const auto candidates = functionIndicesByCallName.find(name.substr(0, name.find('/')));
        if (candidates == functionIndicesByCallName.end())
        {
            return nullptr;
        }
        const std::string plain = runtimeTypes::klass::SignatureUtils::withoutNullability(name);
        for (const size_t index : candidates->second)
        {
            const std::string& declared = functionIndexToName[index];
            if (runtimeTypes::klass::SignatureUtils::withoutNullability(declared) == plain)
            {
                const FunctionNameHandle frame = internFrameName(name);
                frameNameToMeta[frame.id] = &functions.at(declared);
                return frameNameToMeta[frame.id];
            }
        }
        return nullptr;
    }

    void BytecodeProgram::rebuildFrameTables() const {
        frameNameToId.clear();
        frameNameToMeta.assign(frameNameById.size(), nullptr);
        for (uint32_t id = 0; id < frameNameById.size(); ++id) {
            const std::string& name = frameNameById[id];
            frameNameToId.emplace(std::string_view(name), id);
            const auto function = functions.find(name);
            if (function != functions.end()) {
                frameNameToMeta[id] = &function->second;
            }
        }
    }

    FunctionNameHandle BytecodeProgram::internFrameName(std::string_view name) const {
        if (frameTablesStale()) {
            rebuildFrameTables();  // MYT-641: this program is a copy
        }
        auto it = frameNameToId.find(name);
        if (it != frameNameToId.end()) {
            return FunctionNameHandle{ it->second };
        }
        const uint32_t id = static_cast<uint32_t>(frameNameById.size());
        if (id == INVALID_FN_HANDLE.id) {
            throw std::runtime_error("BytecodeProgram: frame-name interner exhausted");
        }
        frameNameById.emplace_back(name);
        frameNameToMeta.push_back(nullptr);
        // Key the map on a string_view into the deque entry. deque::emplace_back
        // does not invalidate references to existing elements, so views from
        // earlier inserts remain valid.
        frameNameToId.emplace(std::string_view(frameNameById.back()), id);
        return FunctionNameHandle{ id };
    }

    const std::string& BytecodeProgram::getFrameName(FunctionNameHandle handle) const {
        // MYT-197: degrade gracefully on stale/cross-program handles so stack
        // traces continue rather than throw mid-format.
        static const std::string kEmpty;
        if (handle.id >= frameNameById.size()) {
            return kEmpty;
        }
        return frameNameById[handle.id];
    }

    const BytecodeProgram::FunctionMetadata* BytecodeProgram::getFunctionMeta(FunctionNameHandle handle) const {
        if (handle.id >= frameNameToMeta.size()) {
            if (!frameTablesStale()) {
                return nullptr;
            }
            // MYT-641: this program is a copy and its tables are still
            // empty. Checked on this path only, so a lookup that is in range
            // costs what it did.
            rebuildFrameTables();
            return handle.id < frameNameToMeta.size() ? frameNameToMeta[handle.id] : nullptr;
        }
        return frameNameToMeta[handle.id];
    }

    const BytecodeProgram::FunctionMetadata* BytecodeProgram::getFunction(const std::string& name) const {
        auto it = functions.find(name);
        return it != functions.end() ? &it->second : nullptr;
    }

    const std::unordered_map<std::string, BytecodeProgram::FunctionMetadata>& BytecodeProgram::getFunctions() const {
        return functions;
    }

    size_t BytecodeProgram::getFunctionIndex(const std::string& name) const {
        auto it = functionNameToIndex.find(name);
        return it != functionNameToIndex.end() ? it->second : SIZE_MAX;
    }

    const BytecodeProgram::FunctionMetadata* BytecodeProgram::getFunctionByIndex(size_t index) const {
        if (index >= functionIndexToName.size()) return nullptr;
        return getFunction(functionIndexToName[index]);
    }

    size_t BytecodeProgram::getFunctionCount() const {
        return functionIndexToName.size();
    }

    void BytecodeProgram::registerGlobalVariable(const GlobalVariableMetadata& metadata) {
        globalVariables.push_back(metadata);
    }

    const std::vector<BytecodeProgram::GlobalVariableMetadata>& BytecodeProgram::getGlobalVariables() const {
        return globalVariables;
    }

    ExceptionTable& BytecodeProgram::getGlobalExceptionTable() {
        return globalExceptionTable;
    }

    const ExceptionTable& BytecodeProgram::getGlobalExceptionTable() const {
        return globalExceptionTable;
    }

    void BytecodeProgram::addSourceLocation(size_t instructionOffset, uint32_t line, uint32_t column, const std::string& filename) {
        // Built before the table can reallocate: `filename` may be the
        // filename of a location already in it (a caller copying one
        // instruction's location to another).
        SourceLocation location{line, column, filename};
        if (instructionOffset >= sourceLocations.size()) {
            sourceLocations.resize(instructionOffset + 1);
        }
        sourceLocations[instructionOffset] = std::move(location);
    }

    const BytecodeProgram::SourceLocation* BytecodeProgram::getSourceLocation(size_t instructionOffset) const {
        if (instructionOffset >= sourceLocations.size() || !sourceLocations[instructionOffset]) {
            return nullptr;
        }
        return &*sourceLocations[instructionOffset];
    }

    void BytecodeProgram::setEntryPoint(size_t offset) {
        entryPoint = offset;
    }

    size_t BytecodeProgram::getEntryPoint() const {
        return entryPoint;
    }

    void BytecodeProgram::setSourceFilePath(const std::string& path) {
        sourceFilePath = path;
    }

    const std::string& BytecodeProgram::getSourceFilePath() const {
        return sourceFilePath;
    }

    void BytecodeProgram::registerClass(const ClassMetadata& classMeta) {
        classes.push_back(classMeta);
    }

    void BytecodeProgram::markTrivialConstructor(const std::string& className, size_t constructorIndex,
                                                 std::vector<std::pair<std::string, size_t>> copies) {
        for (auto& classMeta : classes) {
            if (classMeta.name == className && constructorIndex < classMeta.constructors.size()) {
                auto& ctor = classMeta.constructors[constructorIndex];
                ctor.trivial = true;
                ctor.trivialAssignments = std::move(copies);
                return;
            }
        }
    }

    const std::vector<BytecodeProgram::ClassMetadata>& BytecodeProgram::getClasses() const {
        return classes;
    }

    void BytecodeProgram::addInterface(const InterfaceMetadata& interfaceMeta) {
        interfaces.push_back(interfaceMeta);
    }

    const std::vector<BytecodeProgram::InterfaceMetadata>& BytecodeProgram::getInterfaces() const {
        return interfaces;
    }

    bool BytecodeProgram::hasAsyncFunctions() const {
        // Async-flagged across global functions, instance methods, static
        // methods, and constructors — all registered in `functions` by their
        // fully-qualified names.
        for (const auto& pair : functions) {
            if (pair.second.isAsync) {
                return true;
            }
        }
        return false;
    }

    bool BytecodeProgram::hasAwaitInstructions() const {
        // True iff the program actually uses await (a function may be marked
        // async without ever awaiting).
        for (const auto& instr : instructions) {
            if (instr.opcode == OpCode::AWAIT) {
                return true;
            }
        }
        return false;
    }

    void BytecodeProgram::clearCachedTargets() const {
        for (auto& [ip, state] : cachedStates) {
            state.cachedFuncMetadata = nullptr;
            state.cachedProgram = nullptr;
            state.cachedJitFnPtr = nullptr;
            state.jitProbeDone = false;
            // A shape no receiver has: the promoted opcodes (CALL_METHOD_CACHED
            // and the like) miss and go back to their generic form.
            state.cachedMethodShape = nullptr;
            state.polyShapes.fill(nullptr);
            state.cachedFieldShape = nullptr;
        }
        primitiveWrapperCache.clear();
        staticFieldBindings.reset();  // they keep the fields of a removed class alive
        objectConstructionCache.clear();
    }

    void BytecodeProgram::addAnnotationDeclaration(const AnnotationDeclData& declData) {
        annotationDeclarations.push_back(declData);
    }

    const std::vector<BytecodeProgram::AnnotationDeclData>&
        BytecodeProgram::getAnnotationDeclarations() const {
        return annotationDeclarations;
    }

    void BytecodeProgram::addStaticInitializerFunction(const std::string& functionName) {
        staticInitializerFunctions.push_back(functionName);
    }

    const std::vector<std::string>& BytecodeProgram::getStaticInitializerFunctions() const {
        return staticInitializerFunctions;
    }
}
