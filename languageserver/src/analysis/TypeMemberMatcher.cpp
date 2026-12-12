#include "TypeMemberMatcher.hpp"

#include "TypeNames.hpp"

#include "../../../mType/types/UnifiedType.hpp"

#include <cctype>

namespace mtype::lsp::analysis
{
    TypeArgMap identityBindings(const std::vector<std::string>& params)
    {
        TypeArgMap out;
        for (const auto& p : params) out[p] = p;
        return out;
    }

    TypeArgMap edgeBindings(const std::vector<std::string>& parentParams, const SupertypeEdge& edge)
    {
        TypeArgMap out;
        const auto type = unifiedTypeFromTypeName(edge.spelling);
        if (!type) return out;
        const auto& args = type->getTypeArguments();
        for (std::size_t i = 0; i < parentParams.size() && i < args.size(); ++i) {
            const std::string spelling = typeNameOf(args[i]);
            if (!spelling.empty()) out[parentParams[i]] = spelling;
        }
        return out;
    }

    TypeArgMap composeBindings(const TypeArgMap& toParent, const TypeArgMap& parentToChild)
    {
        TypeArgMap out;
        for (const auto& [param, spelling] : toParent) out[param] = substituteTypeName(spelling, parentToChild);
        return out;
    }

    std::string withoutSpaces(const std::string& spelling)
    {
        std::string out;
        out.reserve(spelling.size());
        for (char c : spelling) {
            if (!std::isspace(static_cast<unsigned char>(c))) out += c;
        }
        return out;
    }

    bool implementsMethod(const TypeMember& member, const MethodShape& base, const TypeArgMap& baseToChild)
    {
        if (member.kind != TypeMemberKind::Method || member.isAbstract || member.isStatic) return false;
        if (member.name != base.name) return false;
        if (base.arity && member.arity != *base.arity) return false;
        if (!base.paramTypes) return true;
        const auto& types = *base.paramTypes;
        if (types.size() != member.paramTypes.size()) return false;
        TypeArgMap bindings = baseToChild;
        for (std::size_t i = 0; i < base.typeParams.size() && i < member.typeParams.size(); ++i) {
            bindings[base.typeParams[i]] = member.typeParams[i];
        }
        for (std::size_t i = 0; i < types.size(); ++i) {
            const std::string expected = withoutSpaces(substituteTypeName(types[i], bindings));
            if (expected != withoutSpaces(member.paramTypes[i])) return false;
        }
        return true;
    }
}
