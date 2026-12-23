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
     * (a host can register one definition under two names, as an alias given
     * to registerLibrarySymbols does; when two libraries
     * hold a class of one name, that name is the first one's) and leave out
     * compiler-internal names ('$' or "__" in front, '<' anywhere).
     * MYT-657: functions too, by name, except the plugin namespace
     * ("__native__" in front), which a plugin's own natives use.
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

        /// MYT-559: the names of classes(env, library), each class's own name
        /// (a second registered name is not a second entry). The plugin ABI's
        /// listClasses.
        static std::vector<std::string> classNames(const EnvPtr& env, const std::optional<std::string>& library);

        /// MYT-559: the class registered under `name` (a script's import
        /// alias is not: it is a name of its file only), or null when there is none or when
        /// the name, or the class's own name, is compiler-internal. A direct
        /// registry lookup, not a scan. The plugin ABI's hasClass.
        static ClassPtr findClass(const EnvPtr& env, const std::string& name);

        /// MYT-657: the global mType functions and the registered natives, one
        /// list in byte order without duplicates, leaving out internal names
        /// except "__native__" ones. Static methods appear as "Class::method".
        /// Functions record no library, so there is no per-library form. The
        /// plugin ABI's listFunctions.
        static std::vector<std::string> functionNames(const EnvPtr& env);

        /// MYT-657: whether functionNames(env) lists `name` (a direct
        /// registry lookup, not a scan). The plugin ABI's hasFunction.
        static bool hasFunction(const EnvPtr& env, const std::string& name);

        /// The library a definition belongs to (MAIN for the main program's).
        static std::string libraryOf(const runtimeTypes::klass::ClassDefinition& classDef);
        static std::string libraryOf(const runtimeTypes::klass::InterfaceDefinition& iface);
    };
}
