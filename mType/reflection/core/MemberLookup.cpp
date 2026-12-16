#include "MemberLookup.hpp"
#include "../../vm/MethodSignature.hpp"

namespace reflection
{
    using runtimeTypes::klass::ClassDefinition;

    namespace
    {
        // The class plus ClassDefinition's 20 ancestors.
        constexpr size_t MAX_CHAIN = 21;

        bool isPublic(ast::AccessModifier modifier)
        {
            return modifier == ast::AccessModifier::PUBLIC;
        }

        // MYT-213: an override hides the ancestor's method; static and
        // instance methods never hide each other.
        std::string signatureKey(const runtimeTypes::klass::MethodDefinition& method,
                                 const std::string& name, bool isStatic)
        {
            auto sig = vm::MethodSignature::fromMethodDefinition(&method);
            return (isStatic ? "S:" : "I:") + sig.toMangledName(name, isStatic);
        }
    }

    std::vector<MemberLookup::ClassPtr> MemberLookup::chainOf(const ClassPtr& cls)
    {
        std::vector<ClassPtr> chain;
        for (auto level = cls; level && chain.size() < MAX_CHAIN; level = level->getParentClass())
        {
            chain.push_back(level);
        }
        return chain;
    }

    std::optional<FieldHit> MemberLookup::findField(const ClassPtr& cls, const std::string& name, bool declaredOnly)
    {
        if (!cls) return std::nullopt;
        if (declaredOnly)
        {
            if (auto field = cls->getField(name)) return FieldHit{cls, field, name};
            return std::nullopt;
        }
        for (const auto& level : chainOf(cls))
        {
            if (auto field = level->getField(name)) return FieldHit{level, field, name};
        }
        return std::nullopt;
    }

    void MemberLookup::appendOwnFields(const ClassPtr& level, bool declaredOnly,
                                       std::unordered_set<std::string>& seen, std::vector<FieldHit>& out)
    {
        auto appendKind = [&](const auto& byName, const std::vector<std::string>& order)
        {
            for (const auto& name : order)
            {
                auto it = byName.find(name);
                if (it == byName.end()) continue;
                // A closer declaration of the name hides this one.
                if (!seen.insert(name).second) continue;
                if (declaredOnly || isPublic(it->second->getAccessModifier()))
                {
                    out.push_back(FieldHit{level, it->second, name});
                }
            }
        };
        appendKind(level->getInstanceFields(), level->getInstanceFieldOrder());
        appendKind(level->getStaticFields(), level->getStaticFieldOrder());
    }

    std::vector<FieldHit> MemberLookup::fields(const ClassPtr& cls, bool declaredOnly)
    {
        std::vector<FieldHit> out;
        std::unordered_set<std::string> seen;
        if (!cls) return out;
        if (declaredOnly)
        {
            appendOwnFields(cls, true, seen, out);
            return out;
        }
        for (const auto& level : chainOf(cls))
        {
            appendOwnFields(level, false, seen, out);
        }
        return out;
    }

    std::optional<MethodHit> MemberLookup::findMethod(const ClassPtr& cls, const std::string& name,
                                                      size_t paramCount, bool declaredOnly)
    {
        if (!cls) return std::nullopt;
        const auto chain = declaredOnly ? std::vector<ClassPtr>{cls} : chainOf(cls);
        for (const auto& level : chain)
        {
            if (auto method = level->findInstanceMethod(name, paramCount)) return MethodHit{level, method, name};
        }
        for (const auto& level : chain)
        {
            if (auto method = level->findStaticMethod(name, paramCount)) return MethodHit{level, method, name};
        }
        return std::nullopt;
    }

    void MemberLookup::appendOwnMethods(const ClassPtr& level, bool declaredOnly,
                                        std::unordered_set<std::string>& seen, std::vector<MethodHit>& out)
    {
        auto appendKind = [&](const auto& byName, const std::vector<std::string>& order, bool isStatic)
        {
            for (const auto& name : order)
            {
                auto it = byName.find(name);
                if (it == byName.end()) continue;
                for (const auto& method : it->second)
                {
                    // MYT-274: compiler-synthesized methods are not listed.
                    if (method->isSynthetic()) continue;
                    if (!declaredOnly)
                    {
                        if (!isPublic(method->getAccessModifier())) continue;
                        if (!seen.insert(signatureKey(*method, name, isStatic)).second) continue;
                    }
                    out.push_back(MethodHit{level, method, name});
                }
            }
        };
        appendKind(level->getInstanceMethods(), level->getInstanceMethodOrder(), false);
        appendKind(level->getStaticMethods(), level->getStaticMethodOrder(), true);
    }

    std::vector<MethodHit> MemberLookup::methods(const ClassPtr& cls, bool declaredOnly)
    {
        std::vector<MethodHit> out;
        std::unordered_set<std::string> seen;
        if (!cls) return out;
        if (declaredOnly)
        {
            appendOwnMethods(cls, true, seen, out);
            return out;
        }
        for (const auto& level : chainOf(cls))
        {
            appendOwnMethods(level, false, seen, out);
        }
        return out;
    }

    std::vector<MethodHit> MemberLookup::methodsNamed(const ClassPtr& cls, const std::string& name,
                                                      std::optional<size_t> arity, bool declaredOnly)
    {
        std::vector<MethodHit> out;
        if (!cls) return out;
        std::unordered_set<std::string> seen;
        auto consider = [&](const ClassPtr& level, const auto& overloads, bool isStatic) {
            for (const auto& method : overloads)
            {
                if (!method) continue;
                size_t count = method->getParameters().size();
                if (!method->isStatic() && count > 0) --count;  // `this`
                if (arity && count != *arity) continue;
                if (seen.insert(signatureKey(*method, name, isStatic)).second)
                {
                    out.push_back(MethodHit{level, method, name});
                }
            }
        };
        const auto chain = declaredOnly ? std::vector<ClassPtr>{cls} : chainOf(cls);
        for (const auto& level : chain)
        {
            consider(level, level->getAllInstanceMethodOverloads(name), false);
            consider(level, level->getSyntheticInstanceMethodOverloads(name), false);
        }
        for (const auto& level : chain)
        {
            consider(level, level->getAllStaticMethodOverloads(name), true);
        }
        return out;
    }

    std::optional<ConstructorHit> MemberLookup::findConstructor(const ClassPtr& cls, size_t paramCount)
    {
        if (!cls) return std::nullopt;
        const auto* found = cls->findConstructor(paramCount);
        if (!found) return std::nullopt;
        for (const auto& constructor : cls->getConstructors())
        {
            if (constructor.get() == found) return ConstructorHit{cls, constructor, cls->getName()};
        }
        return std::nullopt;
    }

    std::vector<ConstructorHit> MemberLookup::constructors(const ClassPtr& cls, bool declaredOnly)
    {
        std::vector<ConstructorHit> out;
        if (!cls) return out;
        for (const auto& constructor : cls->getConstructors())
        {
            if (declaredOnly || isPublic(constructor->getAccessModifier()))
            {
                out.push_back(ConstructorHit{cls, constructor, cls->getName()});
            }
        }
        return out;
    }

    bool MemberLookup::isSameOrSubclass(const ClassPtr& cls, const ClassDefinition* ancestor)
    {
        // No chain vector: this runs on reflective invokes.
        size_t depth = 0;
        for (auto level = cls; level && depth < MAX_CHAIN; level = level->getParentClass(), ++depth)
        {
            if (level.get() == ancestor) return true;
        }
        return false;
    }
}
