#include "EnvironmentMerge.hpp"

#include "../../../mType/environment/Environment.hpp"
#include "../../../mType/environment/registry/AnnotationRegistry.hpp"
#include "../../../mType/environment/registry/ClassRegistry.hpp"
#include "../../../mType/environment/registry/FunctionRegistry.hpp"
#include "../../../mType/environment/registry/InterfaceRegistry.hpp"

namespace mtype::lsp::analysis
{
    namespace
    {
        // One pass over `from`; `keep(kind, name)` decides per definition.
        enum class Kind { Class, Interface, Function, Annotation };

        template <typename Keep>
        void copyDefinitions(const environment::Environment& from, environment::Environment& to, Keep keep)
        {
            if (auto classes = from.getClassRegistry()) {
                for (const auto& name : classes->getAllItemNames()) {
                    if (!keep(Kind::Class, name)) continue;
                    if (auto def = classes->findClass(name)) {
                        try { to.registerClass(name, def); } catch (...) {}
                    }
                }
            }
            if (auto interfaces = from.getInterfaceRegistry()) {
                for (const auto& [name, def] : interfaces->getAllInterfaces()) {
                    if (!keep(Kind::Interface, name)) continue;
                    try { to.registerInterface(name, def); } catch (...) {}
                }
            }
            if (auto functions = from.getFunctionRegistry()) {
                // FunctionRegistry keeps its own overload map; the base
                // registry's getAllItemNames() is always empty, which hid
                // every imported function (MYT-426).
                for (const auto& name : functions->getAllFunctionNames()) {
                    if (!keep(Kind::Function, name)) continue;
                    for (const auto& def : functions->getAllFunctionOverloads(name)) {
                        try { to.registerFunction(name, def); } catch (...) {}
                    }
                }
            }
            // MYT-533 - user-declared annotations; every environment already
            // registers the built-ins itself (Environment::initialize).
            auto annotations = from.getAnnotationRegistry();
            auto target = to.getAnnotationRegistry();
            if (annotations && target) {
                for (const auto& name : annotations->getAllItemNames()) {
                    auto def = annotations->findAnnotation(name);
                    if (!def || def->isBuiltin() || !keep(Kind::Annotation, name)) continue;
                    try { target->registerAnnotation(name, def); } catch (...) {}
                }
            }
        }

        bool hasDefinition(const environment::Environment& env, Kind kind, const std::string& name)
        {
            switch (kind) {
            case Kind::Class: {
                auto classes = env.getClassRegistry();
                return classes && classes->findClass(name) != nullptr;
            }
            case Kind::Interface:
                return env.findInterface(name) != nullptr;
            case Kind::Function: {
                auto functions = env.getFunctionRegistry();
                return functions && !functions->getAllFunctionOverloads(name).empty();
            }
            case Kind::Annotation: {
                auto annotations = env.getAnnotationRegistry();
                return annotations && annotations->hasAnnotation(name);
            }
            }
            return false;
        }
    }

    void registerAll(const environment::Environment& from, environment::Environment& to)
    {
        copyDefinitions(from, to, [](Kind, const std::string&) { return true; });
    }

    void registerMissing(const environment::Environment& from, environment::Environment& to)
    {
        // Checked once per name, before that name is copied, so a missing
        // function brings all of its overloads.
        const environment::Environment& target = to;
        copyDefinitions(from, to, [&target](Kind kind, const std::string& name) {
            return !hasDefinition(target, kind, name);
        });
    }
}
