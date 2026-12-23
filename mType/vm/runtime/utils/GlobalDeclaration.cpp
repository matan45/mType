#include "GlobalDeclaration.hpp"
#include <memory>
#include <string>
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
        env.declareVariable(name, variable);
    }
}
