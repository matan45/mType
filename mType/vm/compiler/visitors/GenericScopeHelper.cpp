#include "GenericScopeHelper.hpp"

#include <algorithm>
#include <cctype>
#include <cstddef>
#include <cstdint>
#include <unordered_set>
#include <vector>
#include "../../bytecode/OpCode.hpp"
#include "../../bytecode/TypeParameterMark.hpp"
#include "../../../errors/TypeException.hpp"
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

        // A type as an operand that its instruction says to be open or not: a
        // type parameter that stands alone needs no mark there.
        uint64_t typeOperand(CompilerContext& ctx, const std::string& typeText)
        {
            const std::string text = runtimeTypeSpelling(typeText);
            return ctx.program.getConstantPool().addString(
                isTypeParamInScope(ctx, text) ? text : markTypeParameters(ctx, text));
        }

        // Emits `open` for a type that names a type parameter in scope, which
        // the VM reads through its binding, else `closed`.
        void emitTypeOp(CompilerContext& ctx, bytecode::OpCode closed, bytecode::OpCode open,
                        const std::string& typeText, ast::ASTNode* node)
        {
            const uint64_t typeIndex = typeOperand(ctx, typeText);
            ctx.emitter.emitWithLocation(mentionsTypeParamInScope(ctx, typeText) ? open : closed, typeIndex, node);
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

    std::unordered_set<std::string> openTypeParameters(std::unordered_set<std::string> declared,
                                                       const std::unordered_map<std::string, std::string>& bindings)
    {
        std::erase_if(declared, [&bindings](const std::string& name) { return bindings.contains(name); });
        return declared;
    }

    std::unordered_set<std::string> calleeTypeParameters(const CompilerContext& ctx,
                                                         const std::vector<std::string>& ownTypeParameters,
                                                         bool isStatic, const std::string& declaringClass)
    {
        std::unordered_set<std::string> names(ownTypeParameters.begin(), ownTypeParameters.end());
        const auto declaring = isStatic ? nullptr : ctx.env->findClass(declaringClass);
        if (declaring)
        {
            for (const auto& parameter : declaring->getGenericParameters())
            {
                names.insert(parameter.name);
            }
        }
        return names;
    }

    types::ExpectedParameter expectedParameter(const std::string& declaredType,
                                               const std::unordered_set<std::string>& calleeTypeParameters,
                                               const std::unordered_map<std::string, std::string>& bindings)
    {
        const auto names = ::types::TypeConversionUtils::typeIdentifiers(declaredType);
        const bool isOpen = std::any_of(names.begin(), names.end(), [&](const std::string& name) {
            return calleeTypeParameters.contains(name) && !bindings.contains(name);
        });
        return {::types::TypeSubstitutionService().resolveGenericType(declaredType, bindings), isOpen};
    }

    std::string typeParamOwnerInScope(const CompilerContext& ctx, const std::string& name)
    {
        const auto declares = [&name](const std::vector<ast::GenericTypeParameter>& parameters) {
            return std::any_of(parameters.begin(), parameters.end(),
                               [&name](const ast::GenericTypeParameter& parameter) { return parameter.name == name; });
        };
        if (ctx.currentFunctionNode && declares(ctx.currentFunctionNode->getGenericTypeParameters()))
        {
            return ctx.currentFunctionNode->getName();
        }
        if (ctx.currentMethodNode && declares(ctx.currentMethodNode->getGenericTypeParameters()))
        {
            return ctx.currentMethodNode->getName();
        }
        return ctx.currentClassNode && declares(ctx.currentClassNode->getGenericParameters())
            ? ctx.currentClassNode->getClassName() : "";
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
        // Sets `out` to the bounds of `name`, if the list declares it.
        bool collectConstraints(const std::vector<ast::GenericTypeParameter>& params, const std::string& name,
                                std::vector<std::string>& out)
        {
            for (const auto& p : params)
            {
                if (p.name == name)
                {
                    out = p.constraints;
                    return true;
                }
            }
            return false;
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

    std::unordered_map<std::string, std::vector<std::string>> typeParametersInScope(const CompilerContext& ctx)
    {
        std::unordered_map<std::string, std::vector<std::string>> scope;
        const auto enter = [&scope](const std::vector<ast::GenericTypeParameter>& parameters) {
            for (const auto& parameter : parameters)
            {
                scope[parameter.name] = parameter.constraints;
            }
        };
        if (ctx.currentClassNode) enter(ctx.currentClassNode->getGenericParameters());
        if (ctx.currentMethodNode) enter(ctx.currentMethodNode->getGenericTypeParameters());
        if (ctx.currentFunctionNode) enter(ctx.currentFunctionNode->getGenericTypeParameters());
        return scope;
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

    std::string markTypeParameters(const CompilerContext& ctx, const std::string& typeText)
    {
        std::string marked;
        for (size_t at = 0; at < typeText.size();)
        {
            size_t end = at;
            while (end < typeText.size() &&
                   (std::isalnum(static_cast<unsigned char>(typeText[end])) || typeText[end] == '_'))
            {
                ++end;
            }
            if (end == at)
            {
                marked += typeText[at++];
                continue;
            }
            const std::string name = typeText.substr(at, end - at);
            if (isTypeParamInScope(ctx, name))
            {
                marked += bytecode::TYPE_PARAMETER_MARK;
            }
            marked += name;
            at = end;
        }
        return marked;
    }

    bool namesKnownTypes(const CompilerContext& ctx, const std::string& typeText)
    {
        const auto names = ::types::TypeConversionUtils::typeIdentifiers(typeText);
        return std::all_of(names.begin(), names.end(), [&ctx](const std::string& name) {
            return isTypeParamInScope(ctx, name) || ctx.env->findClass(name) || ctx.env->findInterface(name) ||
                name == "Object" || name == "Promise" ||
                ::types::TypeConversionUtils::stringToValueType(name) != value::ValueType::OBJECT;
        });
    }

    void requireObjectTypeArguments(const std::vector<std::string>& typeArguments, const ast::SourceLocation& location)
    {
        for (const std::string& typeArgument : typeArguments)
        {
            if (::types::TypeConversionUtils::stringToValueType(typeArgument) == value::ValueType::OBJECT)
            {
                continue;
            }
            throw errors::TypeException("Generic type argument '" + typeArgument + "' is a primitive type. " +
                                            "Generics only support object types. Use wrapper classes instead:\n" +
                                            "  - Use 'Int' instead of 'int'\n" +
                                            "  - Use 'Float' instead of 'float'\n" +
                                            "  - Use 'Bool' instead of 'bool'\n" +
                                            "  - Use 'String' instead of 'string'",
                                        location);
        }
    }

    void emitInstanceOf(CompilerContext& ctx, const std::string& typeText, ast::ASTNode* node)
    {
        emitTypeOp(ctx, bytecode::OpCode::INSTANCEOF, bytecode::OpCode::INSTANCEOF_TYPEPARAM, typeText, node);
    }

    void emitCast(CompilerContext& ctx, const std::string& typeText, ast::ASTNode* node)
    {
        emitTypeOp(ctx, bytecode::OpCode::CAST, bytecode::OpCode::CAST_TYPEPARAM, typeText, node);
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

            operands.push_back(static_cast<uint64_t>(paramNameIdx));
            operands.push_back(static_cast<uint64_t>(kind));
            operands.push_back(typeOperand(ctx, value));
        }

        ctx.emitter.emitWithLocation(bytecode::OpCode::BIND_TYPE_ARGS, operands, node);
    }
}
