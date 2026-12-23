#include "GenericScopeHelper.hpp"

#include <cstddef>
#include <cstdint>
#include <unordered_set>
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
        // Nullability is not part of a type at run time: `f<Apple?>` binds Apple.
        std::string runtimeTypeSpelling(const std::string& value)
        {
            std::string out;
            out.reserve(value.size() + 4);
            for (char c : value)
            {
                if (c == ' ' || c == '?')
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

    bool typeParamInScopeMayBeNullable(const CompilerContext& ctx, const std::string& name)
    {
        // Innermost scope first. project_method_compiler_no_self_mapping:
        // MethodCompiler doesn't push T->T, so method and class are walked
        // explicitly.
        if (ctx.currentFunctionNode && ctx.currentFunctionNode->isGeneric())
        {
            const int r = typeParamNullability(ctx.currentFunctionNode->getGenericTypeParameters(), name);
            if (r != -1) return r == 1;
        }
        if (ctx.currentMethodNode && ctx.currentMethodNode->isGeneric())
        {
            const int r = typeParamNullability(ctx.currentMethodNode->getGenericTypeParameters(), name);
            if (r != -1) return r == 1;
        }
        if (ctx.currentClassNode && ctx.currentClassNode->isGeneric())
        {
            const int r = typeParamNullability(ctx.currentClassNode->getGenericParameters(), name);
            if (r != -1) return r == 1;
        }
        return false;
    }

    namespace
    {
        // Adds the bounds of `name`, if the list declares it. Several bounds
        // are written by repeating the parameter: `<T extends A, T extends B>`.
        bool collectConstraints(const std::vector<ast::GenericTypeParameter>& params, const std::string& name,
                                std::vector<std::string>& out)
        {
            bool declared = false;
            for (const auto& p : params)
            {
                if (p.name == name)
                {
                    declared = true;
                    out.insert(out.end(), p.constraints.begin(), p.constraints.end());
                }
            }
            return declared;
        }
    }

    std::vector<std::string> typeParamConstraintsInScope(const CompilerContext& ctx, const std::string& name)
    {
        // Innermost scope first: it hides an outer parameter of the same name.
        std::vector<std::string> constraints;
        if (ctx.currentFunctionNode &&
            collectConstraints(ctx.currentFunctionNode->getGenericTypeParameters(), name, constraints))
        {
            return constraints;
        }
        if (ctx.currentMethodNode &&
            collectConstraints(ctx.currentMethodNode->getGenericTypeParameters(), name, constraints))
        {
            return constraints;
        }
        if (ctx.currentClassNode)
        {
            collectConstraints(ctx.currentClassNode->getGenericParameters(), name, constraints);
        }
        return constraints;
    }

    std::vector<std::string> typeParamBoundsInScope(const CompilerContext& ctx, const std::string& name)
    {
        std::vector<std::string> bounds;
        std::unordered_set<std::string> visited{name};
        std::vector<std::string> pending = typeParamConstraintsInScope(ctx, name);
        for (size_t next = 0; next < pending.size(); ++next)
        {
            const std::string constraint = ::types::TypeConversionUtils::stripNullable(pending[next]);
            if (!isTypeParamInScope(ctx, constraint))
            {
                bounds.push_back(constraint);
            }
            else if (visited.insert(constraint).second)
            {
                const auto own = typeParamConstraintsInScope(ctx, constraint);
                pending.insert(pending.end(), own.begin(), own.end());
            }
        }
        return bounds;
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

    void emitInstanceOf(CompilerContext& ctx, const std::string& typeText, ast::ASTNode* node)
    {
        const auto op = mentionsTypeParamInScope(ctx, typeText) ? bytecode::OpCode::INSTANCEOF_TYPEPARAM
                                                                : bytecode::OpCode::INSTANCEOF;
        const uint64_t typeIndex = ctx.program.getConstantPool().addString(runtimeTypeSpelling(typeText));
        ctx.emitter.emitWithLocation(op, typeIndex, node);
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
