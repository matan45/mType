#include "CalleeTypeParameters.hpp"
#include <algorithm>
#include <cctype>
#include <string>
#include <unordered_set>
#include "../bytecode/OpCode.hpp"
#include "../../constants/SecurityConstants.hpp"

namespace vm::optimization
{
    using vm::bytecode::BytecodeProgram;
    using vm::bytecode::OpCode;

    namespace
    {
        // Adds the type parameters of `owner` and its ancestors; false when one
        // of them is a class of another program.
        bool addClassParameters(const BytecodeProgram& program, std::string owner,
                                std::unordered_set<std::string>& parameters)
        {
            for (size_t depth = 0; !owner.empty() && depth <= constants::security::MAX_INHERITANCE_DEPTH; ++depth)
            {
                owner = owner.substr(0, owner.find('<'));
                const auto& classes = program.getClasses();
                const auto found = std::find_if(classes.begin(), classes.end(),
                                                [&](const auto& candidate) { return candidate.name == owner; });
                if (found == classes.end())
                {
                    return false;
                }
                parameters.insert(found->genericParameters.begin(), found->genericParameters.end());
                owner = found->parentClassName;
            }
            return true;
        }

        bool namesOneOf(const std::string& type, size_t from, const std::unordered_set<std::string>& names)
        {
            std::string identifier;
            for (size_t i = from; i <= type.size(); ++i)
            {
                const char c = i < type.size() ? type[i] : '\0';
                if (std::isalnum(static_cast<unsigned char>(c)) || c == '_')
                {
                    identifier += c;
                    continue;
                }
                if (!identifier.empty() && names.count(identifier) > 0)
                {
                    return true;
                }
                identifier.clear();
            }
            return false;
        }
    }

    bool CalleeTypeParameters::namedBy(const BytecodeProgram& program,
                                       const BytecodeProgram::FunctionMetadata& callee,
                                       const BytecodeProgram::Instruction& creation)
    {
        const std::string& type =
            program.getConstantPool().getString(static_cast<uint32_t>(creation.inlineOperands[0]));
        // An object's class is no type parameter, an array's element type can be.
        const bool isArray = creation.opcode == OpCode::NEW_ARRAY_MULTI;
        const size_t from = isArray ? 0 : type.find('<');
        const bool isPrimitive = type == "int" || type == "float" || type == "bool" || type == "string";
        if (from == std::string::npos || isPrimitive)
        {
            return false;
        }

        std::unordered_set<std::string> parameters(callee.genericTypeParameters.begin(),
                                                   callee.genericTypeParameters.end());
        const size_t scope = callee.name.find("::");
        const std::string owner = scope == std::string::npos ? std::string() : callee.name.substr(0, scope);
        return !addClassParameters(program, owner, parameters) || namesOneOf(type, from, parameters);
    }
}
