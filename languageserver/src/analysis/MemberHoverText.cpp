#include "MemberHoverText.hpp"

#include "MemberAtCursor.hpp"
#include "SignatureLabel.hpp"
#include "TypeHierarchy.hpp"

#include "../../../mType/ast/AccessModifier.hpp"
#include "../../../mType/environment/registry/FieldDefinition.hpp"

namespace mtype::lsp::analysis
{
    namespace
    {
        MemberScope otherScope(MemberScope scope)
        {
            return scope == MemberScope::Static ? MemberScope::Instance : MemberScope::Static;
        }

        std::string methodsText(const TypeHierarchy& hierarchy, const MemberTarget& target, MemberScope scope)
        {
            std::string out;
            for (const auto& hit : hierarchy.methodsNamed(target.receiverType, target.name, scope)) {
                if (!out.empty()) out += "\n";
                out += formatMethodHover(hit);
            }
            return out;
        }

        std::string fieldText(const TypeHierarchy& hierarchy, const MemberTarget& target, MemberScope scope)
        {
            auto hit = hierarchy.fieldNamed(target.receiverType, target.name, scope);
            return hit ? formatFieldHover(*hit) : std::string{};
        }
    }

    std::string formatMethodHover(const MethodHit& hit)
    {
        return methodSignatureLabel(hit).text;
    }

    std::string formatFieldHover(const FieldHit& hit)
    {
        std::string out = std::string(ast::accessModifierToString(hit.access)) + " ";
        if (hit.isStatic) out += "static ";
        if (hit.field && hit.field->isFinal()) out += "final ";
        return out + hit.owner + "::" + hit.name + " : " + hit.type;
    }

    std::string memberHover(const TypeHierarchy& hierarchy, const MemberTarget& target)
    {
        if (target.receiverType.empty()) return {};
        const auto scope = target.isStatic ? MemberScope::Static : MemberScope::Instance;
        if (target.isField) {
            for (const auto s : {scope, otherScope(scope)}) {
                if (auto text = fieldText(hierarchy, target, s); !text.empty()) return text;
            }
        }
        for (const auto s : {scope, otherScope(scope)}) {
            if (auto text = methodsText(hierarchy, target, s); !text.empty()) return text;
        }
        if (!target.isField) {
            for (const auto s : {scope, otherScope(scope)}) {
                if (auto text = fieldText(hierarchy, target, s); !text.empty()) return text;
            }
        }
        return {};
    }
}
