#pragma once

#include <cstdint>
#include "../../environment/NativeContext.hpp"
#include "../../value/ValueType.hpp"

namespace reflection
{
    class ReflectionContext;

    /**
     * @brief MYT-557: reflective arrays (lib/reflect/Array.mt), Java's
     * java.lang.reflect.Array
     *
     * newInstance makes a one-dimensional array of a component Class, named
     * by the component's canonical name ("int", "Animal", "Box<Int>"), so its
     * getClass() is Class::forName(component + "[]"). It has the plain layout
     * the JIT's NEW_ARRAY gives (null object elements; primitives compact
     * from 16 elements, as every array), never the interpreter's SoA columns.
     *
     * read and write take any array: a NativeArray, or a multi-dimensional
     * array (FlatMultiArray, SparseMultiArray), whose element at an index is a
     * row view. write converts the value to the element type as Field.set
     * converts (InvocationBinder::convert on InvocationPlan::forArrayElement),
     * so the stored value has the element type exactly (a compact int array
     * never changes layout under a JIT-cached data pointer), then makes the
     * compiled store's checks (NativeArrayAccess::checkStore) and stores. A
     * row of a multi-dimensional array is a view and cannot be replaced.
     *
     * Errors (typed, ReflectionErrors): a null or non-array argument, a wrong
     * element type, a negative length and an unusable component are
     * IllegalArgumentException; an index out of range is
     * IndexOutOfBoundsException with the compiled code's message; a
     * multi-dimensional component (an array Class) is
     * UnsupportedOperationException.
     */
    class ArrayAccessor
    {
    public:
        static value::Value newInstance(environment::NativeContext& ctx, ReflectionContext& context,
                                        int64_t componentHandle, int64_t length);

        static int64_t length(environment::NativeContext& ctx, const value::Value& array);

        static value::Value read(environment::NativeContext& ctx, const value::Value& array, int64_t index);

        static void write(environment::NativeContext& ctx, const value::Value& array, int64_t index,
                          const value::Value& newValue);
    };
}
