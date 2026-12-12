#pragma once
#include <cstdint>
#include <memory>
#include <string>
#include "../environment/Environment.hpp"
#include "../types/UnifiedType.hpp"
#include "../value/ValueType.hpp"

namespace reflection
{
    class ReflectionContext;
}

// MYT-600: Class mirrors for array types ("Num[]", "int[][]", "Box<Int>[]").
// This is the array slice of MYT-544: kind predicates (isArray,
// getComponentType), names, and defined answers from every class native.
// Array getClass() still returns a string (MYT-547), and primitive types have
// no Class mirror yet (MYT-544), so an `int[]` component is an error.
namespace reflection::array_mirror
{
    // Modifier flags of an array class: FINAL | ABSTRACT (Java parity; see
    // lib/reflect/Modifier.mt).
    constexpr int ARRAY_CLASS_MODIFIERS = 16 | 32;

    // The array type behind an array Class handle, or nullptr.
    ::types::UnifiedTypePtr typeOf(const ReflectionContext& context, int64_t classHandle);

    // "Box<Int>[]" (canonical, like getName() of a closed generic).
    std::string name(const ::types::UnifiedTypePtr& arrayType);

    // Without type arguments: "Box<Int>[]" -> "Box[]", "int[][]" stays.
    std::string rawName(const ::types::UnifiedTypePtr& arrayType);

    // Empty results for member listings (string[] / handle int[]).
    value::Value emptyStringArray();
    value::Value emptyHandleArray();

    // A Class handle for any reified type: an array gets an array handle, a
    // class its open or closed handle. A primitive (the component of
    // `int[]`) has no mirror yet and throws RuntimeException.
    int64_t mirrorHandleFor(ReflectionContext& context, const ::types::UnifiedTypePtr& type,
                            const std::shared_ptr<environment::Environment>& env);

    // The handle of class Object (an array's superclass), or 0.
    int64_t objectHandle(ReflectionContext& context, const std::shared_ptr<environment::Environment>& env);

    // isAssignableFrom when at least one side is an array handle: identical
    // types, or Object from any array.
    bool isAssignableFrom(const ReflectionContext& context, int64_t targetHandle, int64_t sourceHandle);
}
