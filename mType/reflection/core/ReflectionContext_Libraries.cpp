#include "ReflectionContext.hpp"
#include <string>
#include "DefaultedInstance.hpp"
#include "ProgramCatalog.hpp"
#include "ReflectionErrors.hpp"
#include "../../constants/StdlibContract.hpp"
#include "../../environment/Environment.hpp"
#include "../../value/ObjectInstance.hpp"
#include "../../value/ValueShim.hpp"

// MYT-556: one canonical Library object per loaded library (and one for the
// main program), so `==` on Library objects is identity, as on mirrors. A
// Library holds only its name; it is not a reflection id.
namespace reflection
{
    namespace
    {
        namespace reflect = constants::stdlib::reflect;
        using Kind = ReflectionErrors::Kind;

        std::shared_ptr<runtimeTypes::klass::ClassDefinition> libraryClass(
            const std::shared_ptr<environment::Environment>& env)
        {
            auto classDef = env ? env->findClass(reflect::LIBRARY) : nullptr;
            if (!classDef)
            {
                ReflectionErrors::raise(env, Kind::UnsupportedOperation,
                                        std::string("reflection library class '") + reflect::LIBRARY +
                                            "' is not loaded: import lib/reflect/Class.mt");
            }
            return classDef;
        }
    }

    value::Value ReflectionContext::libraryMirror(const std::shared_ptr<environment::Environment>& env,
                                                  const std::string& name)
    {
        auto it = libraryMirrors.find(name);
        if (it != libraryMirrors.end())
        {
            return it->second;
        }
        auto instance = DefaultedInstance::create(libraryClass(env));
        instance->setField(reflect::LIBRARY_NAME, value::Value(name));
        value::Value mirror(instance);
        libraryMirrors.emplace(name, mirror);
        return mirror;
    }

    std::string ReflectionContext::resolveLibrary(const std::shared_ptr<environment::Environment>& env,
                                                  const value::Value& object)
    {
        auto classDef = libraryClass(env);
        if (!value::isObject(object) || value::asObject(object)->getClassDefinitionRaw() != classDef.get())
        {
            ReflectionErrors::raise(env, Kind::IllegalArgument, "Not a Library");
        }
        const auto instance = value::asObject(object);
        const value::Value nameValue = instance->getFieldValue(reflect::LIBRARY_NAME);
        const std::string name = value::isAnyString(nameValue) ? std::string(value::asStringView(nameValue)) : "";
        auto it = libraryMirrors.find(name);
        const bool current = it != libraryMirrors.end() && value::asObject(it->second).get() == instance.get();
        if (!current || !ProgramCatalog::isLoaded(env, name))
        {
            // Only reflection makes a Library (its constructor is private), so
            // one that is not the current one is from an earlier load.
            ReflectionErrors::raise(env, Kind::IllegalState, "library '" + name + "' is not loaded");
        }
        return name;
    }
}
