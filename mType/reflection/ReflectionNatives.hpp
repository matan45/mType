#pragma once

#include <span>
#include <cstddef>
#include <cstdint>
#include "../value/ValueType.hpp"
#include "../environment/Environment.hpp"
#include "../environment/registry/NativeRegistry.hpp"
#include <memory>
#include <vector>

namespace vm::runtime { class VirtualMachine; }
namespace runtimeTypes::klass { class ClassDefinition; class ObjectInstance; }

namespace reflection
{
    struct FieldMirror;
    struct MethodMirror;
    struct ConstructorMirror;
    class ReflectionContext;

    /**
     * @brief Native functions for the mType reflection API
     *
     * Provides the C++ implementation of reflection operations that are
     * called from mType code. These functions bridge the gap between
     * the mType reflection classes (Class, Field, Method, Constructor)
     * and the underlying C++ runtime type definitions.
     *
     * Usage in mType:
     *   Class clazz = Class::forName("Person");
     *   Field[] fields = clazz.getDeclaredFields();
     *
     * Each native uses the NativeBinder raw-form signature:
     *   (void* userData, NativeContext& ctx, std::span<const Value> args)
     * — userData is unused, ctx supplies env / vm pointers, args is the
     * mType-side argument span.
     */
    class ReflectionNatives
    {
    public:
        /**
         * @brief Register all reflection native functions in the environment
         */
        static void registerAll(std::shared_ptr<environment::Environment> env);

        // MYT-540: a no-op kept for its callers (process exit, the test
        // harness): reflection state lives in each Environment's
        // ReflectionContext and dies with it.
        static void cleanup();

        // MYT-540: resets `owner`'s ReflectionContext (an interpreter's
        // teardown); other interpreters keep theirs. A rebuild resets it
        // through Environment::resetForRebuild.
        static void cleanup(const environment::Environment& owner);

    private:
        using NativeContext = environment::NativeContext;

        // MYT-555: the natives below that take or return a raw int id are the
        // plumbing lib/reflect calls with a mirror's own id (Class.mt passes
        // this._nativeHandle); the public surface is lib/reflect. Each
        // "...Mirror" native (registerMirrorNatives) wraps one of them and
        // returns the canonical mirror(s) instead of ids. The old public
        // int-handle lookups and invokes (__reflect_forName, __reflect_getField,
        // __reflect_invokeMethod, ...) are no longer registered; the functions
        // that remain are the Mirror natives' bases.

        // ========== Class Reflection Natives ==========

        /**
         * @brief Get Class object from class name
         * args[0]: className (String)
         * Returns: the class handle (int; the Mirror twin returns the Class)
         */
        static value::Value __reflect_forName(void* userData, NativeContext& ctx, std::span<const value::Value> args);

        /**
         * @brief Get simple class name (without package)
         * args[0]: classHandle (int)
         * Returns: String
         */
        static value::Value __reflect_getSimpleName(void* userData, NativeContext& ctx, std::span<const value::Value> args);

        /**
         * @brief Get superclass Class object
         * args[0]: classHandle (int)
         * Returns: the superclass handle (int), 0 for none
         */
        static value::Value __reflect_getSuperclass(void* userData, NativeContext& ctx, std::span<const value::Value> args);

        /**
         * @brief Get implemented interfaces as Class array
         * args[0]: classHandle (int)
         * Returns: String[] of the interface names
         */
        static value::Value __reflect_getInterfaces(void* userData, NativeContext& ctx, std::span<const value::Value> args);

        /**
         * @brief Check if class is an interface
         * args[0]: classHandle (int)
         * Returns: bool
         */
        static value::Value __reflect_isInterface(void* userData, NativeContext& ctx, std::span<const value::Value> args);

        /**
         * @brief Check if class is abstract
         * args[0]: classHandle (int)
         * Returns: bool
         */
        static value::Value __reflect_isAbstract(void* userData, NativeContext& ctx, std::span<const value::Value> args);

        /**
         * @brief Check if class is final
         * args[0]: classHandle (int)
         * Returns: bool
         */
        static value::Value __reflect_isFinal(void* userData, NativeContext& ctx, std::span<const value::Value> args);

        /**
         * @brief Check if object is instance of class
         * args[0]: classHandle (int)
         * args[1]: object (ObjectInstance)
         * Returns: bool
         */
        static value::Value __reflect_isInstance(void* userData, NativeContext& ctx, std::span<const value::Value> args);

        /**
         * @brief Check if class is assignable from another
         * args[0]: thisClassHandle (int)
         * args[1]: otherClassHandle (int)
         * Returns: bool
         */
        static value::Value __reflect_isAssignableFrom(void* userData, NativeContext& ctx, std::span<const value::Value> args);

        /**
         * @brief Create new instance using default constructor
         * args[0]: classHandle (int)
         * Returns: new ObjectInstance
         */
        static value::Value __reflect_newInstance(void* userData, NativeContext& ctx, std::span<const value::Value> args);

        /**
         * @brief Check if class is generic
         * args[0]: classHandle (int)
         * Returns: bool
         */
        static value::Value __reflect_isGenericClass(void* userData, NativeContext& ctx, std::span<const value::Value> args);

        /**
         * @brief Get generic type parameters
         * args[0]: classHandle (int)
         * Returns: String[] array of type parameter names
         */
        static value::Value __reflect_getTypeParameters(void* userData, NativeContext& ctx, std::span<const value::Value> args);

        /**
         * @brief Get runtime type arguments bound to a closed parameterized class
         * args[0]: classHandle (int)
         * Returns: int[] array of class handles (empty for open/non-generic classes)
         *
         * For Box<Int>, returns [handle-for-Int]. For the open template Box,
         * returns an empty array. Each returned handle is itself a fully usable
         * class handle — open or closed as appropriate.
         */
        static value::Value __reflect_getTypeArguments(void* userData, NativeContext& ctx, std::span<const value::Value> args);

        /**
         * @brief Whether a class handle is closed (bound to type arguments)
         * args[0]: classHandle (int)
         * Returns: bool
         *
         * True for closed handles such as Box<Int> or Box<Num[]>, false for open
         * templates and non-generic classes. Unlike getTypeArguments it does not
         * need a Class for each argument, so array arguments are fine (MYT-599).
         */
        static value::Value __reflect_isClosed(void* userData, NativeContext& ctx, std::span<const value::Value> args);

        /**
         * @brief MYT-600: true if the handle is an array Class ("Num[]")
         * args[0]: classHandle (int)
         * Returns: bool
         */
        static value::Value __reflect_isArray(void* userData, NativeContext& ctx, std::span<const value::Value> args);

        /**
         * @brief MYT-600: component type of an array Class ("Num[][]" -> "Num[]")
         * args[0]: classHandle (int)
         * Returns: int (component class handle; 0 when not an array). A
         * primitive component (`int[]`) throws: primitives have no mirror yet.
         */
        static value::Value __reflect_getComponentType(void* userData, NativeContext& ctx, std::span<const value::Value> args);

        /**
         * @brief Get class modifier flags
         * args[0]: classHandle (int)
         * Returns: int (modifier flags)
         */
        static value::Value __reflect_getClassModifiers(void* userData, NativeContext& ctx, std::span<const value::Value> args);

        /**
         * @brief Get canonical class name (parameterized form for closed handles)
         * args[0]: classHandle (int)
         * Returns: String
         *
         * For a closed handle representing Box<Int> returns "Box<Int>"; for an
         * open handle returns the raw class name ("Box"). Used to back
         * Class.getName() so nested type arguments render correctly.
         */
        static value::Value __reflect_getName(void* userData, NativeContext& ctx, std::span<const value::Value> args);

        /**
         * @brief Get raw (template-level) class name, stripping any bindings
         * args[0]: classHandle (int)
         * Returns: String
         *
         * Always returns the underlying ClassDefinition's name. Mirrors
         * ValueObject::getClassName() semantics (Option A — the parameterized
         * name lives only on Class.getName, never on the raw class-name path).
         */
        static value::Value __reflect_getRawName(void* userData, NativeContext& ctx, std::span<const value::Value> args);

        // ========== Field Reflection Natives ==========

        /**
         * @brief Get field by name
         * args[0]: classHandle (int)
         * args[1]: fieldName (String)
         * args[2]: declaredOnly (bool)
         * Returns: the field id (int; the Mirror twin returns the Field)
         */
        static value::Value __reflect_getField(void* userData, NativeContext& ctx, std::span<const value::Value> args);

        /**
         * @brief Get all fields
         * args[0]: classHandle (int)
         * args[1]: declaredOnly (bool)
         * Returns: int[] of field ids
         */
        static value::Value __reflect_getFields(void* userData, NativeContext& ctx, std::span<const value::Value> args);

        /**
         * @brief Get field type as Class
         * args[0]: fieldHandle (int)
         * Returns: the declared type's canonical name (String; Field.getTypeName())
         */
        static value::Value __reflect_getFieldType(void* userData, NativeContext& ctx, std::span<const value::Value> args);

        /**
         * @brief Get field declaring class (MYT-542)
         * args[0]: fieldHandle (int)
         * Returns: the open-form handle of the class that declares the member
         */
        static value::Value __reflect_getFieldDeclaringClass(void* userData, NativeContext& ctx, std::span<const value::Value> args);

        /**
         * @brief Get field modifier flags
         * args[0]: fieldHandle (int)
         * Returns: int (modifier flags)
         */
        static value::Value __reflect_getFieldModifiers(void* userData, NativeContext& ctx, std::span<const value::Value> args);

        // ========== Method Reflection Natives ==========

        /**
         * @brief Get method by name and parameter types (MYT-550)
         * args[0]: classHandle (int)
         * args[1]: methodName (String)
         * args[2]: paramTypes (Class[], or int[] of class handles)
         * args[3]: declaredOnly (bool)
         * Returns: the method id (the Mirror twin: the Method)
         */
        static value::Value __reflect_getMethod(void* userData, NativeContext& ctx, std::span<const value::Value> args);

        /**
         * @brief Get method by name and parameter count without allocating a parameter type array
         * args[0]: classHandle (int)
         * args[1]: methodName (String)
         * args[2]: paramCount (int)
         * args[3]: declaredOnly (bool)
         * Returns: Method object
         */
        static value::Value __reflect_getMethodByArity(void* userData, NativeContext& ctx, std::span<const value::Value> args);

        /**
         * @brief Get all methods
         * args[0]: classHandle (int)
         * args[1]: declaredOnly (bool)
         * Returns: int[] of method ids
         */
        static value::Value __reflect_getMethods(void* userData, NativeContext& ctx, std::span<const value::Value> args);

        /**
         * @brief Get method return type as Class
         * args[0]: methodHandle (int)
         * Returns: the return type's canonical name (String)
         */
        static value::Value __reflect_getMethodReturnType(void* userData, NativeContext& ctx, std::span<const value::Value> args);

        /**
         * @brief Get method parameter types as Class array
         * args[0]: methodHandle (int)
         * Returns: String[] of the parameter types' canonical names
         */
        static value::Value __reflect_getMethodParamTypes(void* userData, NativeContext& ctx, std::span<const value::Value> args);

        /**
         * @brief Get method parameter count
         * args[0]: methodHandle (int)
         * Returns: int
         */
        static value::Value __reflect_getMethodParamCount(void* userData, NativeContext& ctx, std::span<const value::Value> args);

        /**
         * @brief Get method declaring class (MYT-542)
         * args[0]: methodHandle (int)
         * Returns: the open-form handle of the class that declares the member
         */
        static value::Value __reflect_getMethodDeclaringClass(void* userData, NativeContext& ctx, std::span<const value::Value> args);

        /**
         * @brief Get method modifier flags
         * args[0]: methodHandle (int)
         * Returns: int (modifier flags)
         */
        static value::Value __reflect_getMethodModifiers(void* userData, NativeContext& ctx, std::span<const value::Value> args);

        /**
         * @brief Check if method is async
         * args[0]: methodHandle (int)
         * Returns: bool
         */
        static value::Value __reflect_isMethodAsync(void* userData, NativeContext& ctx, std::span<const value::Value> args);

        /**
         * @brief Check if method is generic
         * args[0]: methodHandle (int)
         * Returns: bool
         */
        static value::Value __reflect_isMethodGeneric(void* userData, NativeContext& ctx, std::span<const value::Value> args);

        // ========== Constructor Reflection Natives ==========

        /**
         * @brief Get constructor by parameter types (MYT-551)
         * args[0]: classHandle (int)
         * args[1]: paramTypes (Class[], or int[] of class handles)
         * args[2]: declaredOnly (bool)
         * Returns: the constructor id (the Mirror twin: the Constructor)
         */
        static value::Value __reflect_getConstructor(void* userData, NativeContext& ctx, std::span<const value::Value> args);

        /**
         * @brief Get constructor by parameter count without allocating a parameter type array
         * args[0]: classHandle (int)
         * args[1]: paramCount (int)
         * args[2]: declaredOnly (bool)
         * Returns: Constructor object
         */
        static value::Value __reflect_getConstructorByArity(void* userData, NativeContext& ctx, std::span<const value::Value> args);

        /**
         * @brief Get all constructors
         * args[0]: classHandle (int)
         * args[1]: declaredOnly (bool)
         * Returns: int[] of constructor ids
         */
        static value::Value __reflect_getConstructors(void* userData, NativeContext& ctx, std::span<const value::Value> args);

        /**
         * @brief Get constructor parameter types as Class array
         * args[0]: ctorHandle (int)
         * Returns: String[] of the parameter types' canonical names
         */
        static value::Value __reflect_getConstructorParamTypes(void* userData, NativeContext& ctx, std::span<const value::Value> args);

        /**
         * @brief Get constructor parameter count
         * args[0]: ctorHandle (int)
         * Returns: int
         */
        static value::Value __reflect_getConstructorParamCount(void* userData, NativeContext& ctx, std::span<const value::Value> args);

        /**
         * @brief Get constructor modifier flags
         * args[0]: ctorHandle (int)
         * Returns: int (modifier flags)
         */
        static value::Value __reflect_getConstructorModifiers(void* userData, NativeContext& ctx, std::span<const value::Value> args);

        /**
         * @brief Get constructor declaring class (MYT-542)
         * args[0]: ctorHandle (int)
         * Returns: the open-form handle of the class that declares the member
         */
        static value::Value __reflect_getConstructorDeclaringClass(void* userData, NativeContext& ctx, std::span<const value::Value> args);

        // ========== Annotation Reflection Natives ==========

        /**
         * @brief Get class annotations
         * args[0]: classHandle (int)
         * Returns: int[] of annotation ids (own, then @Inherited ones, MYT-554)
         */
        static value::Value __reflect_getClassAnnotations(void* userData, NativeContext& ctx, std::span<const value::Value> args);

        /**
         * @brief Get specific class annotation by name
         * args[0]: classHandle (int)
         * args[1]: annotationName (String)
         * Returns: the annotation id, 0 when absent (own or @Inherited, MYT-554)
         */
        static value::Value __reflect_getClassAnnotation(void* userData, NativeContext& ctx, std::span<const value::Value> args);

        /**
         * @brief Check if class has specific annotation
         * args[0]: classHandle (int)
         * args[1]: annotationName (String)
         * Returns: bool
         */
        static value::Value __reflect_hasClassAnnotation(void* userData, NativeContext& ctx, std::span<const value::Value> args);

        /// MYT-554: (classHandle:int) -> int[] of the class's own annotation
        /// handles (no @Inherited ones); base of __reflect_getDeclaredClassAnnotationsMirror.
        static value::Value __reflect_getDeclaredClassAnnotations(void* userData, NativeContext& ctx, std::span<const value::Value> args);
        /// MYT-554: (classHandle:int, annotationName:string) -> the class's own annotation handle, 0 on a miss.
        static value::Value __reflect_getDeclaredClassAnnotation(void* userData, NativeContext& ctx, std::span<const value::Value> args);

        /**
         * @brief Get method annotations
         * args[0]: methodHandle (int)
         * Returns: Annotation[] array
         */
        static value::Value __reflect_getMethodAnnotations(void* userData, NativeContext& ctx, std::span<const value::Value> args);

        /**
         * @brief Get field annotations
         * args[0]: fieldHandle (int)
         * Returns: Annotation[] array
         */
        static value::Value __reflect_getFieldAnnotations(void* userData, NativeContext& ctx, std::span<const value::Value> args);

        /**
         * @brief Get annotation parameter value
         * args[0]: annotationHandle (int)
         * args[1]: parameterKey (String)
         * Returns: String (parameter value)
         */
        static value::Value __reflect_getAnnotationParam(void* userData, NativeContext& ctx, std::span<const value::Value> args);

        /**
         * @brief Check if annotation has parameter
         * args[0]: annotationHandle (int)
         * args[1]: parameterKey (String)
         * Returns: bool
         */
        static value::Value __reflect_hasAnnotationParam(void* userData, NativeContext& ctx, std::span<const value::Value> args);

        /**
         * @brief Get all annotation parameter keys
         * args[0]: annotationHandle (int)
         * Returns: String[] array
         */
        static value::Value __reflect_getAnnotationParams(void* userData, NativeContext& ctx, std::span<const value::Value> args);

        // ========== Typed Annotation Parameter Accessors (MYT-108) ==========

        /// args: (annotationHandle:int, paramKey:string) -> int (throws on type mismatch)
        static value::Value __reflect_getAnnotationInt(void* userData, NativeContext& ctx, std::span<const value::Value> args);
        /// args: (annotationHandle:int, paramKey:string) -> float
        static value::Value __reflect_getAnnotationFloat(void* userData, NativeContext& ctx, std::span<const value::Value> args);
        /// args: (annotationHandle:int, paramKey:string) -> bool
        static value::Value __reflect_getAnnotationBool(void* userData, NativeContext& ctx, std::span<const value::Value> args);
        /// args: (annotationHandle:int, paramKey:string) -> string
        static value::Value __reflect_getAnnotationString(void* userData, NativeContext& ctx, std::span<const value::Value> args);
        /// args: (annotationHandle:int, paramKey:string) -> Class (handle)
        static value::Value __reflect_getAnnotationClass(void* userData, NativeContext& ctx, std::span<const value::Value> args);
        /// args: (annotationHandle:int, paramKey:string) -> int[] (Class handles)
        static value::Value __reflect_getAnnotationClassArray(void* userData, NativeContext& ctx, std::span<const value::Value> args);
        /// args: (annotationHandle:int, paramKey:string) -> string[] (Class names)
        static value::Value __reflect_getAnnotationClassNames(void* userData, NativeContext& ctx, std::span<const value::Value> args);
        /// args: (annotationHandle:int, paramKey:string) -> int[]
        static value::Value __reflect_getAnnotationIntArray(void* userData, NativeContext& ctx, std::span<const value::Value> args);
        /// args: (annotationHandle:int, paramKey:string) -> float[]
        static value::Value __reflect_getAnnotationFloatArray(void* userData, NativeContext& ctx, std::span<const value::Value> args);
        /// args: (annotationHandle:int, paramKey:string) -> bool[]
        static value::Value __reflect_getAnnotationBoolArray(void* userData, NativeContext& ctx, std::span<const value::Value> args);
        /// args: (annotationHandle:int, paramKey:string) -> string[]
        static value::Value __reflect_getAnnotationStringArray(void* userData, NativeContext& ctx, std::span<const value::Value> args);
        /// args: (annotationHandle:int, paramKey:string) -> bool
        static value::Value __reflect_isAnnotationParamNull(void* userData, NativeContext& ctx, std::span<const value::Value> args);

        // Method-level annotation reflection (singular accessors, MYT-108)
        /// args: (methodHandle:int, annotationName:string) -> Annotation handle or null
        static value::Value __reflect_getMethodAnnotation(void* userData, NativeContext& ctx, std::span<const value::Value> args);
        /// args: (methodHandle:int, annotationName:string) -> bool
        static value::Value __reflect_hasMethodAnnotation(void* userData, NativeContext& ctx, std::span<const value::Value> args);

        // Field-level annotation reflection (MYT-108 M5)
        /// args: (fieldHandle:int, annotationName:string) -> Annotation handle or null
        static value::Value __reflect_getFieldAnnotation(void* userData, NativeContext& ctx, std::span<const value::Value> args);
        /// args: (fieldHandle:int, annotationName:string) -> bool
        static value::Value __reflect_hasFieldAnnotation(void* userData, NativeContext& ctx, std::span<const value::Value> args);

        // Constructor-level annotation reflection (MYT-109)
        /// args: (ctorHandle:int) -> int[] (Annotation handles)
        static value::Value __reflect_getConstructorAnnotations(void* userData, NativeContext& ctx, std::span<const value::Value> args);
        /// args: (ctorHandle:int, annotationName:string) -> Annotation handle or null
        static value::Value __reflect_getConstructorAnnotation(void* userData, NativeContext& ctx, std::span<const value::Value> args);
        /// args: (ctorHandle:int, annotationName:string) -> bool
        static value::Value __reflect_hasConstructorAnnotation(void* userData, NativeContext& ctx, std::span<const value::Value> args);

        // Meta-annotation reflection (MYT-109 3a)
        /// args: (annotationHandle:int, metaAnnotationName:string) -> Annotation handle or null
        static value::Value __reflect_getAnnotationMeta(void* userData, NativeContext& ctx, std::span<const value::Value> args);

        // Parameter-level annotation reflection (MYT-110)
        /// args: (methodHandle:int, paramIndex:int) -> int[] (Annotation handles)
        static value::Value __reflect_getMethodParameterAnnotations(void* userData, NativeContext& ctx, std::span<const value::Value> args);
        /// args: (methodHandle:int, paramIndex:int, annotationName:string) -> Annotation handle or null
        static value::Value __reflect_getMethodParameterAnnotation(void* userData, NativeContext& ctx, std::span<const value::Value> args);
        /// args: (methodHandle:int, paramIndex:int, annotationName:string) -> bool
        static value::Value __reflect_hasMethodParameterAnnotation(void* userData, NativeContext& ctx, std::span<const value::Value> args);

        /// args: (ctorHandle:int, paramIndex:int) -> int[] (Annotation handles)
        static value::Value __reflect_getConstructorParameterAnnotations(void* userData, NativeContext& ctx, std::span<const value::Value> args);
        /// args: (ctorHandle:int, paramIndex:int, annotationName:string) -> Annotation handle or null
        static value::Value __reflect_getConstructorParameterAnnotation(void* userData, NativeContext& ctx, std::span<const value::Value> args);
        /// args: (ctorHandle:int, paramIndex:int, annotationName:string) -> bool
        static value::Value __reflect_hasConstructorParameterAnnotation(void* userData, NativeContext& ctx, std::span<const value::Value> args);

        // MYT-554: Annotation.toObject(). args: (annotationHandle:int) -> the
        // annotation as an object of a synthetic class whose public final
        // fields are its parameters (defaults filled in, Class values as
        // Class mirrors); one object per annotation.
        static value::Value __reflect_annotationToObject(void* userData, NativeContext& ctx, std::span<const value::Value> args);
        /// MYT-555: () -> int, the reflection ABI this engine provides
        /// (constants::stdlib::reflect::ABI_VERSION). Never removed: an older
        /// lib/reflect must always be able to ask.
        static value::Value __reflect_abiVersion(void* userData, NativeContext& ctx, std::span<const value::Value> args);
        /// MYT-554: (annotationHandle:int) -> string, the annotation's name.
        static value::Value __reflect_getAnnotationName(void* userData, NativeContext& ctx, std::span<const value::Value> args);
        /// MYT-554: (annotationHandle:int, key:string) -> the handle of the
        /// class a Class parameter names (as Class::forName resolves it);
        /// base of __reflect_getAnnotationClassValueMirror.
        static value::Value __reflect_getAnnotationClassValue(void* userData, NativeContext& ctx, std::span<const value::Value> args);

        // ========== Parameter Reflection Natives ==========

        /**
         * @brief Get method parameters as Parameter array
         * args[0]: methodHandle (int)
         * Returns: Parameter[] array
         */
        static value::Value __reflect_getMethodParameters(void* userData, NativeContext& ctx, std::span<const value::Value> args);

        /**
         * @brief Get constructor parameters as Parameter array
         * args[0]: ctorHandle (int)
         * Returns: Parameter[] array
         */
        static value::Value __reflect_getConstructorParameters(void* userData, NativeContext& ctx, std::span<const value::Value> args);


        // ========== MYT-543: Canonical Mirror Natives (ReflectionNatives_Mirrors.cpp) ==========
        // Object-returning twins of the lookup natives (`__reflect_<name>Mirror`:
        // the canonical Class/Field/Method/Constructor/Annotation instead of an
        // int id, null for a miss, a typed array for a listing) and the natives
        // that take the canonical mirror itself, so a forged object is refused.
        static void registerMirrorNatives(environment::registry::NativeRegistry& registry, void* context);

        /// args: (field:Field, instance:Object) -> Object
        static value::Value __reflect_fieldGet(void* userData, NativeContext& ctx, std::span<const value::Value> args);
        /// args: (field:Field, instance:Object, value:Object) -> void
        static value::Value __reflect_fieldSet(void* userData, NativeContext& ctx, std::span<const value::Value> args);
        /// args: (method:Method, instance:Object, args:Object[]) -> Object
        static value::Value __reflect_methodInvoke(void* userData, NativeContext& ctx, std::span<const value::Value> args);
        /// args: (ctor:Constructor, args:Object[]) -> Object
        static value::Value __reflect_constructorNewInstance(void* userData, NativeContext& ctx, std::span<const value::Value> args);
        /// MYT-547: what `x.getClass()` compiles to, for every receiver kind
        /// (core/ClassMirrors). args: (receiver:any) -> Class
        static value::Value __reflect_getClassMirror(void* userData, NativeContext& ctx, std::span<const value::Value> args);

        // ========== MYT-544: type kinds (ReflectionNatives_TypeKinds.cpp) ==========
        // args[0] is a class handle of any kind; Mirror twins are registered
        // with the rest (registerTypeKindNatives).
        static void registerTypeKindNatives(environment::registry::NativeRegistry& registry, void* context);

        static value::Value __reflect_isPrimitive(void* userData, NativeContext& ctx, std::span<const value::Value> args);
        static value::Value __reflect_isValueClass(void* userData, NativeContext& ctx, std::span<const value::Value> args);
        static value::Value __reflect_isTypeParameter(void* userData, NativeContext& ctx, std::span<const value::Value> args);
        /// int -> Int (a handle, 0 when there is no box: void, lambda, any non-primitive)
        static value::Value __reflect_getBoxedType(void* userData, NativeContext& ctx, std::span<const value::Value> args);
        /// Int -> int (a handle, 0 for anything but Int, Float, Bool, String)
        static value::Value __reflect_getUnboxedType(void* userData, NativeContext& ctx, std::span<const value::Value> args);
        /// A type parameter's bounds (int[]; [Object] when none declared)
        static value::Value __reflect_getBounds(void* userData, NativeContext& ctx, std::span<const value::Value> args);
        /// The type-parameter handles a class or interface declares (int[])
        static value::Value __reflect_getTypeParameterHandles(void* userData, NativeContext& ctx, std::span<const value::Value> args);

        // ========== MYT-556: discovery (ReflectionNatives_Discovery.cpp) ==========
        // lib/reflect's Library and Class.getLibrary/getSourceFile; the catalog
        // is core/ProgramCatalog. A Library argument is resolved through
        // ReflectionContext::resolveLibrary, a Class through resolveMirror.
        static void registerDiscoveryNatives(environment::registry::NativeRegistry& registry, void* context);

        /// (): Library[], the main program first, then the loaded libraries by name
        static value::Value __reflect_getLoadedLibraries(void* userData, NativeContext& ctx, std::span<const value::Value> args);
        /// (Library): Class[] of its classes, by name
        static value::Value __reflect_getLibraryClasses(void* userData, NativeContext& ctx, std::span<const value::Value> args);
        /// (Library): Class[] of its interfaces, by name
        static value::Value __reflect_getLibraryInterfaces(void* userData, NativeContext& ctx, std::span<const value::Value> args);
        /// (Library, string): Class[] of its classes carrying the annotation
        static value::Value __reflect_getLibraryClassesWithAnnotation(void* userData, NativeContext& ctx, std::span<const value::Value> args);
        /// (string): Class[] of every class carrying the annotation, program-wide
        static value::Value __reflect_findClassesWithAnnotation(void* userData, NativeContext& ctx, std::span<const value::Value> args);
        /// (Class): Library? of a class or interface; null for any other kind
        static value::Value __reflect_getClassLibrary(void* userData, NativeContext& ctx, std::span<const value::Value> args);
        /// (Class): string, the file declaring a class or interface; "" when unknown
        static value::Value __reflect_getClassSourceFile(void* userData, NativeContext& ctx, std::span<const value::Value> args);

        // ========== MYT-557: reflective arrays (ReflectionNatives_Array.cpp) ==========
        // lib/reflect/Array.mt; every check in core/ArrayAccessor.
        static void registerArrayNatives(environment::registry::NativeRegistry& registry, void* context);

        /// (Class componentType, int length): a new componentType[length]
        static value::Value __reflect_arrayNewInstance(void* userData, NativeContext& ctx, std::span<const value::Value> args);
        /// (Object? array): its length (a multi-dimensional array's first dimension)
        static value::Value __reflect_arrayGetLength(void* userData, NativeContext& ctx, std::span<const value::Value> args);
        /// (Object? array, int index): the element (a row view of a multi-dimensional array)
        static value::Value __reflect_arrayGet(void* userData, NativeContext& ctx, std::span<const value::Value> args);
        /// (Object? array, int index, Object? value): stores the converted value
        static value::Value __reflect_arraySet(void* userData, NativeContext& ctx, std::span<const value::Value> args);

        // ========== MYT-546: member types (ReflectionNatives_MemberTypes.cpp) ==========
        // Class handles of declared types (Mirror twins in registerMirrorNatives)
        // and nullability; args[0] is a member (or class) handle.
        static void registerMemberTypeNatives(environment::registry::NativeRegistry& registry, void* context);

        static value::Value __reflect_getFieldTypeHandle(void* userData, NativeContext& ctx, std::span<const value::Value> args);
        static value::Value __reflect_isFieldNullable(void* userData, NativeContext& ctx, std::span<const value::Value> args);
        static value::Value __reflect_getMethodReturnTypeHandle(void* userData, NativeContext& ctx, std::span<const value::Value> args);
        static value::Value __reflect_isMethodReturnNullable(void* userData, NativeContext& ctx, std::span<const value::Value> args);
        static value::Value __reflect_getMethodParamTypeHandles(void* userData, NativeContext& ctx, std::span<const value::Value> args);
        static value::Value __reflect_getMethodParamNullability(void* userData, NativeContext& ctx, std::span<const value::Value> args);
        static value::Value __reflect_getConstructorParamTypeHandles(void* userData, NativeContext& ctx, std::span<const value::Value> args);
        static value::Value __reflect_getConstructorParamNullability(void* userData, NativeContext& ctx, std::span<const value::Value> args);
        static value::Value __reflect_getMethodTypeParameterHandles(void* userData, NativeContext& ctx, std::span<const value::Value> args);
        static value::Value __reflect_getMethodTypeParameterNames(void* userData, NativeContext& ctx, std::span<const value::Value> args);
        static value::Value __reflect_getInterfaceHandles(void* userData, NativeContext& ctx, std::span<const value::Value> args);
        // MYT-656: the supertypes through the receiver's type arguments (Mirror twins only).
        static value::Value __reflect_getGenericSuperclass(void* userData, NativeContext& ctx, std::span<const value::Value> args);
        static value::Value __reflect_getGenericInterfaceHandles(void* userData, NativeContext& ctx, std::span<const value::Value> args);

        // ========== MYT-543: access-checked operations (ReflectionNatives_Access.cpp) ==========
        // Shared by the int-handle natives and the mirror natives, so the two
        // cannot drift apart. `accessible` is the member's setAccessible flag.
        // MYT-553: field reads and writes are core/FieldAccessor.
        // MYT-550: binds the call to exactly `method` (InvocationBinder) and
        // runs it; `receiver` is ignored for a static method.
        static value::Value invokeChecked(NativeContext& ctx, ReflectionContext& context, const MethodMirror& method,
                                          int64_t methodId, const value::Value& receiver, const value::Value& args,
                                          bool accessible, const std::string& funcName);
        // MYT-551: exactly `ctor`, instantiating its class (a closed view's
        // Box<Int> included), with its arguments checked and converted.
        static value::Value constructChecked(NativeContext& ctx, ReflectionContext& context,
                                             const ConstructorMirror& ctor, const value::Value& args,
                                             bool accessible, const std::string& funcName);
        // MYT-551: a class with no constructor definitions (Object, a native
        // class) built without one.
        static value::Value constructDefault(NativeContext& ctx, ReflectionContext& context, int64_t classHandle);
        // MYT-550: the class handles of a parameter-type array (Class objects,
        // or class handles from code that calls the int natives).
        static std::vector<int64_t> classHandles(NativeContext& ctx, ReflectionContext& context,
                                                 const value::Value& types, const std::string& funcName);

        // ========== Helper Methods ==========
        static void validateArgCount(std::span<const value::Value> args, size_t expected, const std::string& funcName);
        static int64_t extractInt(const value::Value& arg, const std::string& funcName, const std::string& paramName);
        // MYT-317: returns by value so STRING_INLINE (which has no backing
        // std::string) materializes correctly. Callers using `const std::string&`
        // get the standard temporary-lifetime-extension to the reference.
        static std::string extractString(const value::Value& arg, const std::string& funcName, const std::string& paramName);
        static bool extractBool(const value::Value& arg, const std::string& funcName, const std::string& paramName);
        static std::shared_ptr<runtimeTypes::klass::ObjectInstance> extractObject(
            const value::Value& arg, const std::string& funcName, const std::string& paramName);
        static std::string valueTypeToTypeName(value::ValueType type);
        // An int[] of reflection handles, in order.
        static value::Value toHandleArray(const std::vector<int64_t>& handles);
    };

} // namespace reflection
