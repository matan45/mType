#include "TypeDeclarationClash.hpp"
#include "ClassDefinition.hpp"
#include "ClassRegistry.hpp"
#include "InterfaceDefinition.hpp"
#include "InterfaceRegistry.hpp"
#include "../Environment.hpp"

namespace environment::registry
{
    namespace
    {
        using Origin = TypeDeclarationClash::Origin;

        std::string fileName(const std::string& path)
        {
            return path.substr(path.rfind('/') + 1);  // the whole path without a '/'
        }

        bool sameDeclaration(const Origin& a, const Origin& b)
        {
            if (a.shape == 0 || b.shape == 0) return true;  // nothing to compare
            if (a.shape != b.shape) return false;
            return a.sourceFile.empty() || b.sourceFile.empty() || fileName(a.sourceFile) == fileName(b.sourceFile);
        }

        std::string describe(const Origin& origin)
        {
            const std::string owner = origin.library.empty() ? "the program" : "library '" + origin.library + "'";
            return origin.sourceFile.empty() ? owner : owner + " (" + origin.sourceFile + ")";
        }

        // Files of one name are most often two versions of one file, such as a
        // standard library class: renaming is no help there.
        std::string remedy(const Origin& first, const Origin& second)
        {
            const std::string file = fileName(first.sourceFile);
            if (file.empty() || file != fileName(second.sourceFile)) return "rename one of them";
            return "build both with the same " + file + ", or rename one of them";
        }

        std::optional<std::string> compare(const std::string& kind, const std::string& name, const Origin& registered,
                                           const Origin& candidate)
        {
            if (registered.library == candidate.library || sameDeclaration(registered, candidate)) return std::nullopt;
            // The program is named first.
            const Origin& first = candidate.library.empty() ? candidate : registered;
            const Origin& second = candidate.library.empty() ? registered : candidate;
            return kind + " '" + name + "' is declared by " + describe(first) + " and by " + describe(second) +
                   ", and the two declarations are not the same. A program and its libraries have one " + kind +
                   " per name: " + remedy(first, second);
        }
    }

    std::optional<std::string> TypeDeclarationClash::ofClass(const Environment& environment, const std::string& name,
                                                             const Origin& candidate)
    {
        const auto registry = environment.getClassRegistry();
        const auto registered = registry ? registry->findClass(name) : nullptr;
        return registered ? compare("class", name, registered->getOrigin(), candidate) : std::nullopt;
    }

    std::optional<Origin> TypeDeclarationClash::otherCode(const Environment& environment, const std::string& name,
                                                          const Origin& candidate)
    {
        const auto registry = environment.getClassRegistry();
        const auto registered = registry ? registry->findClass(name) : nullptr;
        if (!registered) return std::nullopt;
        const Origin& origin = registered->getOrigin();
        const bool known = origin.code != 0 && candidate.code != 0;
        const bool differs = known && origin.code != candidate.code && origin.library != candidate.library;
        return differs && sameDeclaration(origin, candidate) ? std::optional(origin) : std::nullopt;
    }

    std::optional<std::string> TypeDeclarationClash::ofInterface(const Environment& environment,
                                                                 const std::string& name, const Origin& candidate)
    {
        const auto registry = environment.getInterfaceRegistry();
        const auto registered = registry ? registry->findInterface(name) : nullptr;
        // An interface has no code that could differ: the same shape is the
        // same declaration, in whatever file it is.
        if (registered && registered->getOrigin().shape == candidate.shape) return std::nullopt;
        return registered ? compare("interface", name, registered->getOrigin(), candidate) : std::nullopt;
    }
}
