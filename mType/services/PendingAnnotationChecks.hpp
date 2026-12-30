#pragma once
#include <memory>
#include <vector>

namespace environment
{
    class Environment;
}

namespace runtimeTypes::klass
{
    class ClassDefinition;
}

namespace services
{
    /**
     * MYT-719: annotation checks (and the defaults they fill in) of a compiled
     * program's classes. A program that loads its libraries itself is
     * registered before them, so a class that names their types waits here
     * until a library load brings the last of those.
     */
    class PendingAnnotationChecks
    {
    public:
        using Definition = std::shared_ptr<runtimeTypes::klass::ClassDefinition>;

        // Checks `definition` now, or keeps it for recheck().
        void checkOrWait(const Definition& definition, const std::shared_ptr<environment::Environment>& environment);
        // Checks the waiting classes that a library load completed.
        void recheck(const std::shared_ptr<environment::Environment>& environment);

    private:
        std::vector<std::weak_ptr<runtimeTypes::klass::ClassDefinition>> waiting;
    };
}
