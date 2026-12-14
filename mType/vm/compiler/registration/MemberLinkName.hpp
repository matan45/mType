#pragma once

#include <string>
#include <utility>
#include <vector>
#include "../../../value/ParameterType.hpp"

namespace ast::nodes::classes
{
    class MethodNode;
}

namespace vm::compiler::registration
{
    /**
     * @brief MYT-545: the key a compiled method or constructor is registered
     * under in the program's function table
     *
     * One definition shared by the compiler (MethodCompilerHelper registers the
     * function under it), the class metadata (.mtc v19 `linkName`) and the
     * source registrar (MethodDefinition / ConstructorDefinition::getLinkName),
     * so the three cannot drift apart.
     *
     * Methods: "Class::name/T1,T2[$static]" — the declared parameter types
     * without `this` and without `?` (MethodSignature::toMangledName).
     * Constructors: "Class::<init>[/T1,T2]" — each parameter's display name.
     */
    struct MemberLinkName
    {
        static std::string method(const ast::nodes::classes::MethodNode& node, const std::string& className);

        static std::string constructor(const std::vector<std::pair<std::string, value::ParameterType>>& params,
                                       const std::string& className);

        /// The "T1,T2" part of a constructor's link name (empty for no parameters).
        static std::string constructorSignature(const std::vector<std::pair<std::string, value::ParameterType>>& params);
    };
}
