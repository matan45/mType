#include "ListIteration.hpp"
#include "../../../constants/StdlibContract.hpp"
#include "../../../environment/registry/ClassDefinition.hpp"
#include "../../../value/ObjectInstance.hpp"

namespace vm::runtime::utils
{
    namespace stdlib = ::constants::stdlib;

    bool ListIteration::overridesIterator(const value::Value& list)
    {
        if (!value::isAnyObject(list)) return false;
        const auto* instance = value::asObjectInstanceRaw(list);
        const auto* listClass = instance ? instance->getClassDefinitionRaw() : nullptr;
        if (!listClass) return false;
        if (listClass->isUnloaded()) return true;
        if (listClass->getName() == stdlib::arrayList::NAME) return false;
        const auto& found = listClass->findInstanceMethodCachedEntry(stdlib::iterable::ITERATOR, 0);
        return found.method && found.definingClassName != stdlib::arrayList::NAME;
    }
}
