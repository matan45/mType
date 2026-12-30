#pragma once

#include <memory>
#include "../../bytecode/BytecodeProgram.hpp"

namespace ast::nodes::classes
{
    class InterfaceNode;
}

namespace environment
{
    class Environment;
}

namespace vm::compiler::registration
{
    /**
     * @brief The serialized description of an interface declaration (moved
     * out of BytecodeCompiler, MYT-545)
     *
     * Methods with their declared types, nullability and type parameters
     * (with bounds), the interface's type-parameter bounds, and its retained
     * annotations (SOURCE retention dropped, as for classes).
     */
    bytecode::BytecodeProgram::InterfaceMetadata interfaceMetadata(
        const ast::nodes::classes::InterfaceNode& interfaceNode,
        const std::shared_ptr<environment::Environment>& environment);
}
