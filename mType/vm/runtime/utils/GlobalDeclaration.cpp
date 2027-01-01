#include "GlobalDeclaration.hpp"
#include <memory>
#include <string>
#include <utility>
#include "../../bytecode/BytecodeProgram.hpp"
#include "../../../environment/Environment.hpp"
#include "../../../environment/registry/VariableDefinition.hpp"
#include "../../../value/ValueTypeUtils.hpp"

namespace vm::runtime::utils
{
    void GlobalDeclaration::declare(environment::Environment& env, const bytecode::BytecodeProgram& program,
                                    size_t nameIndex, size_t typeIndex, bool isFinal, const value::Value& value)
    {
        const auto& constants = program.getConstantPool();
        const std::string& name = constants.getString(nameIndex);
        auto variable = std::make_shared<runtimeTypes::global::VariableDefinition>(
            name, value::ValueTypeUtils::getValueType(value), value, isFinal);
        const std::string& declaredType = constants.getString(typeIndex);
        if (declaredType != "auto")
        {
            variable->setDeclaredType(declaredType);
        }
        // The instructions that read a global remember its definition
        // (LOAD_VAR_CACHED), so a program that runs again fills in the one it has.
        if (const auto declared = env.findVariable(name)) *declared = std::move(*variable);
        else env.declareVariable(name, std::move(variable));
    }
}
