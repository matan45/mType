#include "GenericScopeHelper.hpp"

#include <cstddef>
#include <cstdint>
#include <vector>
#include "../../bytecode/OpCode.hpp"
#include "../../../types/TypeConversionUtils.hpp"

#include "../../../ast/nodes/classes/ClassNode.hpp"
#include "../../../ast/nodes/classes/MethodNode.hpp"
#include "../../../ast/nodes/functions/FunctionNode.hpp"

namespace vm::compiler::visitors
{
    namespace
    {
        // MYT-603: the VM compares a bound type name with the full type names
        // it rebuilds at run time ("Pair<Num, Tag>", the GenericType::toString
        // spelling), but call-site type arguments are parsed without spaces
        // ("Pair<Num,Tag>"). Stage every value in the run-time spelling.
        std::string runtimeTypeSpelling(const std::string& value)
        {
            std::string out;
            out.reserve(value.size() + 4);
            for (char c : value)
            {
                if (c == ' ')
                {
                    continue;
                }
                out += c;
                if (c == ',')
                {
                    out += ' ';
                }
            }
            return out;
        }
    }

    bool isTypeParamInScope(const CompilerContext& ctx, const std::string& name)
    {
        if (ctx.currentClassNode)
        {
            for (const auto& p : ctx.currentClassNode->getGenericParameters())
            {
                if (p.name == name) return true;
            }
        }
        if (ctx.currentMethodNode)
        {
            for (const auto& p : ctx.currentMethodNode->getGenericTypeParameters())
            {
                if (p.name == name) return true;
            }
        }
        if (ctx.currentFunctionNode)
        {
            for (const auto& p : ctx.currentFunctionNode->getGenericTypeParameters())
            {
                if (p.name == name) return true;
            }
        }
        return false;
    }

    int typeParamNullability(const std::vector<ast::GenericTypeParameter>& params,
                             const std::string& name)
    {
        for (const auto& p : params)
        {
            if (p.name != name) continue;
            if (p.constraints.empty()) return 1;
            for (const auto& c : p.constraints)
            {
                if (::types::TypeConversionUtils::isNullableType(c)) return 1;
            }
            return 0;
        }
        return -1;
    }

    bool mentionsTypeParamInScope(const CompilerContext& ctx, const std::string& typeText)
    {
        for (const auto& identifier : ::types::TypeConversionUtils::typeIdentifiers(typeText))
        {
            if (isTypeParamInScope(ctx, identifier))
            {
                return true;
            }
        }
        return false;
    }

    void emitBindTypeArgs(CompilerContext& ctx,
                          ast::ASTNode* node,
                          const std::unordered_map<std::string, std::string>& bindings)
    {
        if (bindings.empty())
        {
            return;
        }

        std::vector<uint64_t> operands;
        operands.reserve(1 + 3 * bindings.size());
        operands.push_back(static_cast<uint64_t>(bindings.size()));

        for (const auto& [paramName, value] : bindings)
        {
            const auto kind = mentionsTypeParamInScope(ctx, value)
                ? bytecode::TypeArgValueKind::ForwardFromCaller
                : bytecode::TypeArgValueKind::Concrete;
            size_t paramNameIdx = ctx.program.getConstantPool().addString(paramName);
            size_t valueIdx = ctx.program.getConstantPool().addString(runtimeTypeSpelling(value));

            operands.push_back(static_cast<uint64_t>(paramNameIdx));
            operands.push_back(static_cast<uint64_t>(kind));
            operands.push_back(static_cast<uint64_t>(valueIdx));
        }

        ctx.emitter.emitWithLocation(bytecode::OpCode::BIND_TYPE_ARGS, operands, node);
    }
}
