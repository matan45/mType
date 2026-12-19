#include "ProgramCatalog.hpp"
#include <algorithm>
#include <set>
#include <string_view>
#include <unordered_set>
#include "ClassAnnotations.hpp"
#include "../../environment/Environment.hpp"
#include "../../environment/registry/ClassDefinition.hpp"
#include "../../environment/registry/FunctionRegistry.hpp"
#include "../../environment/registry/NativeRegistry.hpp"
#include "../../environment/registry/InterfaceDefinition.hpp"
#include "../../environment/registry/InterfaceRegistry.hpp"

namespace reflection
{
    namespace
    {
        using ClassPtr = ProgramCatalog::ClassPtr;
        using InterfacePtr = ProgramCatalog::InterfacePtr;

        bool isInternal(const std::string& name)
        {
            return name.empty() || name.front() == '$' || name.rfind("__", 0) == 0 ||
                   name.find('<') != std::string::npos;
        }

        // MYT-657: a function name a plugin can use: not internal, or in the
        // plugin namespace ("__native__name", which CompileTimeValidator
        // lets a script call without a declaration).
        bool isVisibleFunction(const std::string& name)
        {
            constexpr std::string_view pluginNamespace = "__native__";
            if (name.size() > pluginNamespace.size() && name.rfind(pluginNamespace, 0) == 0)
            {
                return name.find('<') == std::string::npos;
            }
            return !isInternal(name);
        }

        bool inLibrary(const std::string& origin, const std::optional<std::string>& library)
        {
            if (!library) return true;
            return *library == ProgramCatalog::MAIN ? origin.empty() : origin == *library;
        }

        template<typename Definition>
        void sortByName(std::vector<std::shared_ptr<Definition>>& definitions)
        {
            std::sort(definitions.begin(), definitions.end(),
                      [](const auto& a, const auto& b) { return a->getName() < b->getName(); });
        }

        std::vector<ClassPtr> allClasses(const ProgramCatalog::EnvPtr& env)
        {
            std::vector<ClassPtr> result;
            auto registry = env ? env->getClassRegistry() : nullptr;
            if (!registry) return result;
            std::unordered_set<const void*> seen;
            for (const auto& name : registry->getAllItemNames())
            {
                auto classDef = registry->findClass(name);
                if (classDef && !isInternal(classDef->getName()) && seen.insert(classDef.get()).second)
                {
                    result.push_back(classDef);
                }
            }
            return result;
        }

        std::vector<InterfacePtr> allInterfaces(const ProgramCatalog::EnvPtr& env)
        {
            std::vector<InterfacePtr> result;
            auto registry = env ? env->getInterfaceRegistry() : nullptr;
            if (!registry) return result;
            std::unordered_set<const void*> seen;
            for (const auto& [name, iface] : registry->getAllInterfaces())
            {
                if (iface && !isInternal(iface->getName()) && seen.insert(iface.get()).second)
                {
                    result.push_back(iface);
                }
            }
            return result;
        }
    }

    std::vector<std::string> ProgramCatalog::libraries(const EnvPtr& env)
    {
        std::set<std::string> names;
        if (env)
        {
            for (const auto& name : env->getLoadedLibraryNames()) names.insert(name);
        }
        for (const auto& classDef : allClasses(env)) names.insert(classDef->getOrigin().library);
        for (const auto& iface : allInterfaces(env)) names.insert(iface->getOrigin().library);
        names.erase(std::string());
        std::vector<std::string> result{MAIN};
        result.insert(result.end(), names.begin(), names.end());
        return result;
    }

    bool ProgramCatalog::isLoaded(const EnvPtr& env, const std::string& library)
    {
        const auto names = libraries(env);
        return std::find(names.begin(), names.end(), library) != names.end();
    }

    std::vector<ClassPtr> ProgramCatalog::classes(const EnvPtr& env, const std::optional<std::string>& library)
    {
        std::vector<ClassPtr> result;
        for (auto& classDef : allClasses(env))
        {
            if (inLibrary(classDef->getOrigin().library, library)) result.push_back(std::move(classDef));
        }
        sortByName(result);
        return result;
    }

    std::vector<InterfacePtr> ProgramCatalog::interfaces(const EnvPtr& env, const std::optional<std::string>& library)
    {
        std::vector<InterfacePtr> result;
        for (auto& iface : allInterfaces(env))
        {
            if (inLibrary(iface->getOrigin().library, library)) result.push_back(std::move(iface));
        }
        sortByName(result);
        return result;
    }

    std::vector<ClassPtr> ProgramCatalog::classesWithAnnotation(const EnvPtr& env,
                                                               const std::optional<std::string>& library,
                                                               const std::string& annotationName)
    {
        std::vector<ClassPtr> result;
        for (auto& classDef : classes(env, library))
        {
            if (ClassAnnotations::carries(env, *classDef, annotationName)) result.push_back(std::move(classDef));
        }
        return result;
    }

    std::vector<std::string> ProgramCatalog::classNames(const EnvPtr& env, const std::optional<std::string>& library)
    {
        std::vector<std::string> names;
        for (const auto& classDef : classes(env, library)) names.push_back(classDef->getName());
        return names;
    }

    ProgramCatalog::ClassPtr ProgramCatalog::findClass(const EnvPtr& env, const std::string& name)
    {
        auto registry = env ? env->getClassRegistry() : nullptr;
        if (!registry || isInternal(name)) return nullptr;
        auto classDef = registry->findClass(name);
        return classDef && !isInternal(classDef->getName()) ? classDef : nullptr;
    }

    std::vector<std::string> ProgramCatalog::functionNames(const EnvPtr& env)
    {
        std::vector<std::string> names;
        if (!env) return names;
        if (auto functions = env->getFunctionRegistry())
        {
            for (auto& name : functions->getAllFunctionNames())
            {
                if (isVisibleFunction(name)) names.push_back(std::move(name));
            }
        }
        if (auto natives = env->getNativeRegistry())
        {
            for (auto& name : natives->getAllNativeFunctionNames())
            {
                if (isVisibleFunction(name)) names.push_back(std::move(name));
            }
        }
        std::sort(names.begin(), names.end());
        names.erase(std::unique(names.begin(), names.end()), names.end());
        return names;
    }

    bool ProgramCatalog::hasFunction(const EnvPtr& env, const std::string& name)
    {
        if (!env || !isVisibleFunction(name)) return false;
        auto functions = env->getFunctionRegistry();
        if (functions && functions->hasFunction(name)) return true;
        auto natives = env->getNativeRegistry();
        return natives && natives->hasNativeFunction(name);
    }

    std::string ProgramCatalog::libraryOf(const runtimeTypes::klass::ClassDefinition& classDef)
    {
        const std::string& library = classDef.getOrigin().library;
        return library.empty() ? std::string(MAIN) : library;
    }

    std::string ProgramCatalog::libraryOf(const runtimeTypes::klass::InterfaceDefinition& iface)
    {
        const std::string& library = iface.getOrigin().library;
        return library.empty() ? std::string(MAIN) : library;
    }
}
