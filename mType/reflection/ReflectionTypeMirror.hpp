#pragma once
#include <cstdint>
#include <memory>
#include <string>
#include <vector>
#include "../ast/nodes/annotations/AnnotationNode.hpp"
#include "../environment/Environment.hpp"
#include "../value/ValueType.hpp"

namespace reflection
{
    class ReflectionContext;
    struct TypeMirrorRecord;
}

// MYT-544 (arrays: MYT-600, ReflectionArrayMirror): what every class native
// answers for a Class handle with no ClassDefinition — an array, interface,
// primitive or type parameter. Each class native keeps its class path and
// asks these when getClass() is null.
namespace reflection::type_mirror
{
    // Modifier bits (lib/reflect/Modifier.mt).
    constexpr int PUBLIC = 1;
    constexpr int FINAL = 16;
    constexpr int ABSTRACT = 32;
    constexpr int INTERFACE = 512;

    /// The record of a non-class handle; throws "Invalid class handle" when
    /// `handle` is neither a class nor a type mirror.
    const TypeMirrorRecord& recordOf(ReflectionContext& context, int64_t handle);

    /// MYT-547: the "lambda" mirror (kind Primitive, type lambda): what a
    /// lambda's getClass() and a lambda-typed member's type answer. Not a
    /// primitive for isPrimitive().
    bool isLambda(const TypeMirrorRecord& record);

    /// Arrays and primitives PUBLIC|FINAL|ABSTRACT (Java), interfaces
    /// PUBLIC|ABSTRACT|INTERFACE (+FINAL), type parameters none.
    int modifiers(ReflectionContext& context, int64_t handle);

    /// Without type arguments: "Box<Int>[]" -> "Box[]", "Comparable<Int>" ->
    /// "Comparable"; primitives and type parameters by name.
    std::string rawName(ReflectionContext& context, int64_t handle);

    /// An array's superclass is Object; the other kinds have none (0).
    int64_t superclass(ReflectionContext& context, int64_t handle, const std::shared_ptr<environment::Environment>& env);

    /// An interface's extended interfaces as declared; none for the others.
    std::vector<std::string> interfaceNames(ReflectionContext& context, int64_t handle);

    /// An interface's type-parameter names; none for the others.
    std::vector<std::string> typeParameterNames(ReflectionContext& context, int64_t handle);

    /// Whether an interface declares type parameters.
    bool isGeneric(ReflectionContext& context, int64_t handle);

    /// A closed interface's type arguments as handles; none for the others.
    std::vector<int64_t> typeArguments(ReflectionContext& context, int64_t handle,
                                       const std::shared_ptr<environment::Environment>& env);

    /// Whether this is a closed interface ("Comparable<Int>").
    bool isClosed(ReflectionContext& context, int64_t handle);

    /// An interface's annotations; none for the others.
    std::vector<std::shared_ptr<ast::nodes::annotations::AnnotationNode>> annotations(ReflectionContext& context,
                                                                                       int64_t handle);

    /// An array's element handle; 0 (null) for the others.
    int64_t componentType(ReflectionContext& context, int64_t handle, const std::shared_ptr<environment::Environment>& env);

    /// "array class", "interface", "primitive type" or "type parameter".
    std::string kindName(ReflectionContext& context, int64_t handle);

    /// newInstance on a non-class mirror: InstantiationException
    /// ("Cannot instantiate interface: Drawable").
    [[noreturn]] void rejectInstantiation(ReflectionContext& context, int64_t handle,
                                          const std::shared_ptr<environment::Environment>& env);

    value::Value stringArray(const std::vector<std::string>& strings);
}
