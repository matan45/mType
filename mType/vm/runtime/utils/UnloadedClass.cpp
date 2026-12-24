#include "UnloadedClass.hpp"
#include "ErrorLocationHelper.hpp"
#include "../../../environment/Environment.hpp"
#include "../../../value/PrimitiveTypeTag.hpp"

namespace vm::runtime::utils
{
    namespace
    {
        // An Int is the number it holds, in a field the runtime itself reads:
        // the Int class loaded now, if there is one, has the methods for it.
        bool isServedByLoadedBox(const std::string& className, const std::shared_ptr<environment::Environment>& env)
        {
            return value::classNameToPrimitiveTag(className) != value::PrimitiveTypeTag::NONE && env &&
                   env->findClass(className);
        }
    }

    void UnloadedClass::requireLoadedOwner(const ClassDefinition& receiverClass, const std::string& owner,
                                           const std::string& methodName,
                                           const std::shared_ptr<environment::Environment>& env)
    {
        // An unloaded class owns its parent, so the pointer outlives the copy.
        for (const auto* current = &receiverClass; current && current->isUnloaded();
             current = current->getParentClass().get())
        {
            if (current->getName() == owner)
            {
                if (isServedByLoadedBox(owner, env)) return;
                ErrorLocationHelper::throwUserException(
                    env, "IllegalStateException",
                    "Cannot call " + owner + "::" + methodName + ": " + reason(*current));
            }
        }
    }

    std::string UnloadedClass::reason(const ClassDefinition& unloaded)
    {
        const std::string declared = "declared class '" + unloaded.getName() + "'";
        const std::string& library = unloaded.getOrigin().library;
        return library.empty() ? "the program that " + declared + " was replaced"
                               : "library '" + library + "', which " + declared + ", is no longer loaded";
    }

    std::string UnloadedClass::because(const ClassDefinition* classDef)
    {
        return classDef && classDef->isUnloaded() ? ": " + reason(*classDef) : std::string();
    }
}
