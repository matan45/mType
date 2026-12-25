#include "BytecodeProgram.hpp"
#include <string_view>
#include <utility>

// Compiling only appends to a program, and only to the functions, constants
// and handlers of the body at hand. So taking code back is a matter of lengths.
namespace vm::bytecode
{
    ExceptionTable* BytecodeProgram::exceptionTableOf(const std::string& name)
    {
        if (name.empty())
        {
            return &globalExceptionTable;
        }
        const auto function = functions.find(name);
        return function == functions.end() ? nullptr : &function->second.exceptionTable;
    }

    BytecodeProgram::Checkpoint BytecodeProgram::checkpoint(const std::string& body) const
    {
        const auto* function = getFunction(body);
        return {instructions.size(),
                constantPool.integers.size(),
                constantPool.floats.size(),
                constantPool.strings.size(),
                functionIndexToName.size(),
                frameNameById.size(),
                nextLambdaIndex,
                lambdaInterfaceTable.size(),
                globalVariables.size(),
                topLevelLocalCount,
                topLevelLocalNames,
                body,
                body.empty() ? globalExceptionTable : function ? function->exceptionTable : ExceptionTable()};
    }

    void BytecodeProgram::takeBack(Checkpoint since)
    {
        instructions.resize(since.instructions);
        if (sourceLocations.size() > since.instructions)
        {
            sourceLocations.resize(since.instructions);
        }
        takeBackConstants(since);
        takeBackFunctions(since);
        nextLambdaIndex = since.nextLambdaIndex;
        lambdaInterfaceTable.shrinkTo(since.lambdaInterfaces);
        globalVariables.resize(since.globalVariables);
        topLevelLocalCount = since.topLevelLocalCount;
        topLevelLocalNames = std::move(since.topLevelLocalNames);
        if (auto* handlers = exceptionTableOf(since.body))
        {
            *handlers = std::move(since.handlers);
        }
        invalidateFusionUnsafeTargets();
    }

    void BytecodeProgram::takeBackConstants(const Checkpoint& since)
    {
        constantPool.integers.resize(since.integers);
        constantPool.floats.resize(since.floats);
        for (size_t i = since.strings; i < constantPool.strings.size(); ++i)
        {
            constantPool.stringIndexMap.erase(constantPool.strings[i]);
        }
        constantPool.strings.resize(since.strings);
    }

    void BytecodeProgram::takeBackFunctions(const Checkpoint& since)
    {
        for (; functionIndexToName.size() > since.functions; functionIndexToName.pop_back())
        {
            const std::string& name = functionIndexToName.back();
            const auto sameCallName = functionIndicesByCallName.find(name.substr(0, name.find('/')));
            sameCallName->second.pop_back();
            if (sameCallName->second.empty())
            {
                functionIndicesByCallName.erase(sameCallName);
            }
            functionNameToIndex.erase(name);
            functions.erase(name);
        }
        for (; frameNameById.size() > since.frameNames; frameNameById.pop_back())
        {
            frameNameToId.erase(std::string_view(frameNameById.back()));
        }
        frameNameToMeta.resize(since.frameNames);
        invalidateFunctionRanges();
        methodKeyIndexOwner = nullptr;
    }
}
