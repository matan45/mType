#pragma once

#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace environment
{
    class Environment;
}

namespace runtimeTypes::klass
{
    class ClassDefinition;
    class InterfaceDefinition;
}

namespace reflection
{
    /**
     * @brief MYT-556: what the running program holds, by library
     *
     * A library is a loaded .mtcLib, plus the pseudo-library "<main>" (MAIN)
     * for everything else: the program compiled from source or loaded from a
     * .mtc, the stdlib classes it imports, Object and host classes
     * (DefinitionOrigin). Everything is read from the class and interface
     * registries on each call, so an unload, a rebuild or a hot reload needs
     * no invalidation.
     *
     * Listings are sorted by name (byte order), de-duplicated by definition
     * (an import alias registers one definition twice) and leave out
     * compiler-internal names ('$' or "__" in front, '<' anywhere).
     * classesWithAnnotation applies Class.hasAnnotation's rule (MYT-554:
     * an @Inherited annotation of a superclass counts).
     */
    class ProgramCatalog
    {
    public:
        using EnvPtr = std::shared_ptr<environment::Environment>;
        using ClassPtr = std::shared_ptr<runtimeTypes::klass::ClassDefinition>;
        using InterfacePtr = std::shared_ptr<runtimeTypes::klass::InterfaceDefinition>;

        static constexpr const char* MAIN = "<main>";

        /// MAIN first, then every loaded library (marked loaded, or owning a
        /// live definition), by name.
        static std::vector<std::string> libraries(const EnvPtr& env);

        /// Whether `library` is MAIN or a library libraries() lists.
        static bool isLoaded(const EnvPtr& env, const std::string& library);

        /// The classes (interfaces) of `library`, or of every library.
        static std::vector<ClassPtr> classes(const EnvPtr& env, const std::optional<std::string>& library);
        static std::vector<InterfacePtr> interfaces(const EnvPtr& env, const std::optional<std::string>& library);

        static std::vector<ClassPtr> classesWithAnnotation(const EnvPtr& env, const std::optional<std::string>& library,
                                                           const std::string& annotationName);

        /// The library a definition belongs to (MAIN for the main program's).
        static std::string libraryOf(const runtimeTypes::klass::ClassDefinition& classDef);
        static std::string libraryOf(const runtimeTypes::klass::InterfaceDefinition& iface);
    };
}
