#include "PendingAnnotationChecks.hpp"
#include <utility>
#include "../environment/Environment.hpp"
#include "../environment/registry/ClassDefinition.hpp"
#include "../validation/AnnotationValidator.hpp"

namespace services
{
    void PendingAnnotationChecks::checkOrWait(const Definition& definition,
                                              const std::shared_ptr<environment::Environment>& environment)
    {
        using ::validation::AnnotationValidator;
        if (definition->hasUnresolvedAncestor() ||
            AnnotationValidator::needsUnloadedDefinition(*definition, *environment))
        {
            waiting.push_back(definition);
            return;
        }
        AnnotationValidator::validateClassAnnotations(definition, environment);
    }

    void PendingAnnotationChecks::recheck(const std::shared_ptr<environment::Environment>& environment)
    {
        const auto candidates = std::exchange(waiting, {});
        try
        {
            for (const auto& candidate : candidates)
            {
                // Gone: replaced by a reload of the program, or a rebuild.
                if (const auto definition = candidate.lock()) checkOrWait(definition, environment);
            }
        }
        catch (...)
        {
            // The library is refused: they wait for the next one.
            waiting = candidates;
            throw;
        }
    }
}
