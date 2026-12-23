#include "TypeKindClash.hpp"
#include "ClassDefinition.hpp"
#include "ClassRegistry.hpp"
#include "DefinitionOrigin.hpp"
#include "InterfaceDefinition.hpp"
#include "InterfaceRegistry.hpp"
#include "../Environment.hpp"

namespace environment::registry
{
    namespace
    {
        using runtimeTypes::klass::DefinitionOrigin;

        // Where the definition of the other kind comes from.
        std::optional<DefinitionOrigin> otherKind(const Environment& environment, const std::string& name,
                                                  TypeKindClash::Kind kind)
        {
            if (kind == TypeKindClash::Kind::Class)
            {
                const auto registry = environment.getInterfaceRegistry();
                const auto found = registry ? registry->findInterface(name) : nullptr;
                return found ? std::optional(found->getOrigin()) : std::nullopt;
            }
            const auto registry = environment.getClassRegistry();
            const auto found = registry ? registry->findClass(name) : nullptr;
            return found ? std::optional(found->getOrigin()) : std::nullopt;
        }

        std::string describe(const std::string& name, TypeKindClash::Kind kind, const DefinitionOrigin& other)
        {
            const bool isClass = kind == TypeKindClash::Kind::Class;
            std::string text = (isClass ? "class '" : "interface '") + name + "' is already defined as " +
                               (isClass ? "an interface" : "a class");
            if (!other.library.empty()) return text + " by library '" + other.library + "'";
            return other.sourceFile.empty() ? text : text + " in " + other.sourceFile;
        }
    }

    std::optional<std::string> TypeKindClash::find(const Environment& environment, const std::string& name, Kind kind)
    {
        const auto other = otherKind(environment, name, kind);
        return other ? std::optional(describe(name, kind, *other)) : std::nullopt;
    }

    std::optional<std::string> TypeKindClash::withLibrary(const Environment& environment, const std::string& name,
                                                          Kind kind)
    {
        const auto other = otherKind(environment, name, kind);
        return other && !other->library.empty() ? std::optional(describe(name, kind, *other)) : std::nullopt;
    }
}
