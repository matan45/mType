#pragma once
#include <cstddef>
#include <cstdint>
#include "../../../value/ObjectInstance.hpp"
#include "../../../value/ValueShim.hpp"

namespace vm::runtime::utils
{
    /**
     * The class test every generated equals starts with: both sides are
     * objects of one runtime class, as Object's default equals asks. Testing
     * for the declaring class instead let an A equal a B extends A that did not
     * equal it back.
     */
    class SameClassEquality
    {
    public:
        static bool sameClass(const value::Value& self, const value::Value& other)
        {
            if (!value::isAnyObject(self) || !value::isAnyObject(other)) return false;
            const auto* definition = value::asObjectInstanceRaw(self)->getClassDefinitionRaw();
            return definition && definition == value::asObjectInstanceRaw(other)->getClassDefinitionRaw();
        }

        // STRUCT_EQ_INT: the same class and equal ints at `count` slots.
        template <typename SlotAt>
        static bool equalInts(const value::Value& self, const value::Value& other, size_t count, SlotAt&& slotAt)
        {
            if (!sameClass(self, other)) return false;
            const auto* a = value::asObjectInstanceRaw(self);
            const auto* b = value::asObjectInstanceRaw(other);
            if (!a->hasFieldVector() || !b->hasFieldVector()) return false;
            for (size_t i = 0; i < count; ++i)
            {
                if (intAt(*a, slotAt(i)) != intAt(*b, slotAt(i))) return false;
            }
            return true;
        }

    private:
        static int64_t intAt(const runtimeTypes::klass::ObjectInstance& object, size_t slot)
        {
            const value::Value& field = object.getFieldByIndex(slot);
            return value::isInt(field) ? value::asInt(field) : 0;
        }
    };
}
