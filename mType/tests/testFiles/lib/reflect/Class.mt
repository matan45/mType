// Class.mt - the mType reflection API: Class, Field, Method, Constructor and
// Parameter (MYT-546: one file, so members can name Class and Class can name
// them; an import cycle is an error). Field.mt, Method.mt, Constructor.mt and
// Parameter.mt import this file, so importing any of them still works.
//
// NAMES THE RUNTIME READS (MYT-569): pinned in mType/constants/StdlibContract.hpp
// (constants::stdlib::reflect). MYT-543: the engine builds the canonical
// instances of Class, Field, Method and Constructor natively and writes these
// fields by slot. Rename here and there together, or the stdlibContractNames
// test in CollectionsTestSuite fails.
//   class: Class         fields: _nativeHandle, _className
//   class: Field         fields: _nativeHandle, _classHandle, _name (+ _accessible, AccessibleObject.mt)
//   class: Method        fields: _nativeHandle, _classHandle, _name (+ _accessible, AccessibleObject.mt)
//   class: Constructor   fields: _nativeHandle, _classHandle (+ _accessible, AccessibleObject.mt)

import * from "AccessibleObject.mt";
import * from "Modifier.mt";
import * from "Annotation.mt";
import * from "../exceptions/ClassNotFoundException.mt";
import * from "../exceptions/IllegalAccessException.mt";
import * from "../exceptions/IllegalArgumentException.mt";
import * from "../exceptions/InstantiationException.mt";
import * from "../exceptions/InvocationTargetException.mt";
import * from "../exceptions/NoSuchFieldException.mt";
import * from "../exceptions/NoSuchMethodException.mt";
import * from "../exceptions/UnsupportedOperationException.mt";

// One Class for every type (MYT-544): classes, interfaces, arrays,
// primitives (int, float, bool, string, void, lambda), value classes and
// type parameters; the is* predicates tell them apart.
class Class {
    // Native handle to the type
    private int _nativeHandle;
    private string _className;

    // Private constructor. MYT-543: the engine builds the one canonical
    // Class of each type natively (this constructor does not run), so
    // forName, getClass(), getSuperclass() and getTypeArguments() return the
    // same object for the same type and == compares types.
    private constructor(int handle, string name) {
        this._nativeHandle = handle;
        this._className = name;
    }

    // The Class of a type name: "Box", "Box<Int>", "Drawable", "int",
    // "int[]", "Comparable<Int>", "void".
    public static function forName(string className): Class {
        return __reflect_forNameMirror(className);
    }

    // The canonical name: "Box<Int>" for a closed generic, "Num[]" for an
    // array, "int" for a primitive, "T" for a type parameter.
    public function getName(): string {
        return __reflect_getName(this._nativeHandle);
    }

    // MYT-546: string concatenation and print show the name.
    public function toString(): string {
        return this.getName();
    }

    // The name without type arguments ("Box<Int>" -> "Box", "Box<Int>[]" -> "Box[]").
    public function getRawName(): string {
        return __reflect_getRawName(this._nativeHandle);
    }

    // The simple name (no package)
    public function getSimpleName(): string {
        return __reflect_getSimpleName(this._nativeHandle);
    }

    // The superclass, or null (an interface, primitive or type parameter has none; an array's is Object)
    public function getSuperclass(): Class? {
        return __reflect_getSuperclassMirror(this._nativeHandle);
    }

    // MYT-546: the interfaces a class implements (an interface: those it
    // extends). A type argument that names a type parameter is erased:
    // `implements Comparable<T>` gives Comparable.
    public function getInterfaces(): Class[] {
        return __reflect_getInterfacesMirror(this._nativeHandle);
    }

    // The same as declared ("Comparable<T>").
    public function getInterfaceNames(): string[] {
        return __reflect_getInterfaces(this._nativeHandle);
    }

    // MYT-544: an interface (open or closed)
    public function isInterface(): bool {
        return __reflect_isInterface(this._nativeHandle);
    }

    public function isAbstract(): bool {
        return __reflect_isAbstract(this._nativeHandle);
    }

    public function isFinal(): bool {
        return __reflect_isFinal(this._nativeHandle);
    }

    // MYT-544: a primitive (int, float, bool, string, void, lambda)
    public function isPrimitive(): bool {
        return __reflect_isPrimitive(this._nativeHandle);
    }

    // MYT-544: a value class (Int, Float, Bool, String, any `value class`)
    public function isValueClass(): bool {
        return __reflect_isValueClass(this._nativeHandle);
    }

    // MYT-544: a type parameter ("T" of Box; each declarer's is its own)
    public function isTypeParameter(): bool {
        return __reflect_isTypeParameter(this._nativeHandle);
    }

    // MYT-544: int -> Int, float -> Float, bool -> Bool, string -> String; null otherwise.
    public function getBoxedType(): Class? {
        return __reflect_getBoxedTypeMirror(this._nativeHandle);
    }

    // MYT-544: Int -> int, Float -> float, Bool -> bool, String -> string; null otherwise.
    public function getUnboxedType(): Class? {
        return __reflect_getUnboxedTypeMirror(this._nativeHandle);
    }

    // MYT-544: a type parameter's bounds ([Object] when none is declared;
    // `T extends Comparable<T>` gives Comparable); empty for other kinds.
    public function getBounds(): Class[] {
        return __reflect_getBoundsMirror(this._nativeHandle);
    }

    // Whether a value of `other` is a value of this type: superclasses and
    // interfaces (transitively), closed generics by their arguments, arrays
    // invariant, primitives only themselves (no boxing).
    public function isAssignableFrom(Class other): bool {
        return __reflect_isAssignableFrom(this._nativeHandle, other._nativeHandle);
    }

    // MYT-544: `obj isClassOf` this type (value objects too); false for null.
    public function isInstance(Object? obj): bool {
        return __reflect_isInstance(this._nativeHandle, obj);
    }

    // A new instance through the no-argument constructor (MYT-551, as
    // Java): a non-public one throws IllegalAccessException, a class without
    // one InstantiationException, as do an abstract class, an interface, an
    // array, a primitive and a type parameter (MYT-544). A closed generic
    // (forName("Box<Int>")) makes a Box<Int>.
    public function newInstance(): Object {
        return __reflect_newInstance(this._nativeHandle);
    }

    // Modifier flags (Modifier.PUBLIC/PRIVATE, FINAL, ABSTRACT, VALUE, INTERFACE)
    public function getModifiers(): int {
        return __reflect_getClassModifiers(this._nativeHandle);
    }

    // Whether the class or interface declares type parameters
    public function isGeneric(): bool {
        return __reflect_isGenericClass(this._nativeHandle);
    }

    // MYT-546: the declared type parameters, as Class (isTypeParameter()).
    public function getTypeParameters(): Class[] {
        return __reflect_getTypeParametersMirror(this._nativeHandle);
    }

    public function getTypeParameterNames(): string[] {
        return __reflect_getTypeParameters(this._nativeHandle);
    }

    // The type arguments of a closed generic (Box<Int> -> [Int]); empty for
    // an open template or a non-generic type.
    public function getTypeArguments(): Class[] {
        return __reflect_getTypeArgumentsMirror(this._nativeHandle);
    }

    // An open template or a non-generic type (forName("Box"), not "Box<Int>").
    public function isOpen(): bool {
        return !this.isClosed();
    }

    // A closed (parameterized) generic: forName("Box<Int>").
    public function isClosed(): bool {
        return __reflect_isClosed(this._nativeHandle);
    }

    // MYT-600: an array type ("Num[]", "int[][]").
    public function isArray(): bool {
        return __reflect_isArray(this._nativeHandle);
    }

    // MYT-600: the element type of an array ("Num[][]" -> "Num[]", "int[]" -> int), or null.
    public function getComponentType(): Class? {
        return __reflect_getComponentTypeMirror(this._nativeHandle);
    }

    // A public field by name (includes inherited fields)
    public function getField(string name): Field {
        return __reflect_getFieldMirror(this._nativeHandle, name, false);
    }

    // A declared field by name (this class only, any access level)
    public function getDeclaredField(string name): Field {
        return __reflect_getFieldMirror(this._nativeHandle, name, true);
    }

    // All public fields (includes inherited)
    public function getFields(): Field[] {
        return __reflect_getFieldsMirror(this._nativeHandle, false);
    }

    // All declared fields (this class only, any access level)
    public function getDeclaredFields(): Field[] {
        return __reflect_getFieldsMirror(this._nativeHandle, true);
    }

    // A public method by name and parameter count (an interface: its own or
    // inherited). MYT-550: when more than one method of the name has that
    // many parameters it throws IllegalArgumentException: pick one by its
    // parameter types with getMethod(name, Class[]).
    public function getMethod(string name, int paramCount): Method {
        return __reflect_getMethodByArityMirror(this._nativeHandle, name, paramCount, false);
    }

    // A declared method by name and parameter count (ambiguity: as getMethod)
    public function getDeclaredMethod(string name, int paramCount): Method {
        return __reflect_getMethodByArityMirror(this._nativeHandle, name, paramCount, true);
    }

    // MYT-550: a public method by name and parameter types (includes
    // inherited methods): its declared types, or their erasure (Object for
    // a parameter `T`, Box for `Box<Int>`).
    public function getMethod(string name, Class[] parameterTypes): Method {
        return __reflect_getMethodMirror(this._nativeHandle, name, parameterTypes, false);
    }

    // MYT-550: a declared method by name and parameter types
    public function getDeclaredMethod(string name, Class[] parameterTypes): Method {
        return __reflect_getMethodMirror(this._nativeHandle, name, parameterTypes, true);
    }

    // All public methods (includes inherited)
    public function getMethods(): Method[] {
        return __reflect_getMethodsMirror(this._nativeHandle, false);
    }

    // All declared methods (this class only, any access level)
    public function getDeclaredMethods(): Method[] {
        return __reflect_getMethodsMirror(this._nativeHandle, true);
    }

    // A public constructor by parameter count (MYT-551: more than one with
    // that many parameters throws IllegalArgumentException). Looked up on a
    // closed generic (Box<Int>), it makes that type.
    public function getConstructor(int paramCount): Constructor {
        return __reflect_getConstructorByArityMirror(this._nativeHandle, paramCount, false);
    }

    // A declared constructor by parameter count
    public function getDeclaredConstructor(int paramCount): Constructor {
        return __reflect_getConstructorByArityMirror(this._nativeHandle, paramCount, true);
    }

    // MYT-551: a public constructor by parameter types: its declared types,
    // their erasure, or on a closed generic the type arguments (Int for `T`
    // on Box<Int>).
    public function getConstructor(Class[] parameterTypes): Constructor {
        return __reflect_getConstructorMirror(this._nativeHandle, parameterTypes, false);
    }

    // MYT-551: a declared constructor by parameter types
    public function getDeclaredConstructor(Class[] parameterTypes): Constructor {
        return __reflect_getConstructorMirror(this._nativeHandle, parameterTypes, true);
    }

    // All public constructors
    public function getConstructors(): Constructor[] {
        return __reflect_getConstructorsMirror(this._nativeHandle, false);
    }

    // All declared constructors (any access level)
    public function getDeclaredConstructors(): Constructor[] {
        return __reflect_getConstructorsMirror(this._nativeHandle, true);
    }

    // The annotations on the class or interface declaration
    public function getAnnotations(): Annotation[] {
        return __reflect_getClassAnnotationsMirror(this._nativeHandle);
    }

    public function getAnnotation(string name): Annotation? {
        return __reflect_getClassAnnotationMirror(this._nativeHandle, name);
    }

    public function hasAnnotation(string name): bool {
        return __reflect_hasClassAnnotation(this._nativeHandle, name);
    }

    // Deprecated (MYT-543): compare mirrors with == instead; the raw handle
    // stays for code that still calls the int-handle natives directly.
    public function getNativeHandle(): int {
        return this._nativeHandle;
    }
}

class Field extends AccessibleObject {
    private int _nativeHandle;
    private int _classHandle;
    private string _name;

    // MYT-543: private. The engine builds the one canonical Field of each
    // field natively (this constructor does not run); repeated lookups of the
    // same field return the same object.
    private constructor(int handle, int classHandle, string name) : super() {
        this._nativeHandle = handle;
        this._classHandle = classHandle;
        this._name = name;
    }

    public function getName(): string {
        return this._name;
    }

    // MYT-546: the declared type (`Box<T> next` gives the raw Box; a bare
    // `T` gives the type parameter T). Nullability is apart: isNullable().
    public function getType(): Class {
        return __reflect_getFieldTypeMirror(this._nativeHandle);
    }

    // The declared type's canonical name ("Box<Int>", "int[]", "T").
    public function getTypeName(): string {
        return __reflect_getFieldType(this._nativeHandle);
    }

    // MYT-546: declared `?`
    public function isNullable(): bool {
        return __reflect_isFieldNullable(this._nativeHandle);
    }

    // MYT-546: the class that declares the field (the ancestor, for an
    // inherited field reached through a subclass; MYT-542).
    public function getDeclaringClass(): Class {
        return __reflect_getFieldDeclaringClassMirror(this._nativeHandle);
    }

    // Deprecated (MYT-546): getDeclaringClass().
    public function getDeclaringClassHandle(): int {
        return __reflect_getFieldDeclaringClass(this._nativeHandle);
    }

    public function getModifiers(): int {
        return __reflect_getFieldModifiers(this._nativeHandle);
    }

    public function isStatic(): bool {
        return Modifier::isStatic(this.getModifiers());
    }

    public function isFinal(): bool {
        return Modifier::isFinal(this.getModifiers());
    }

    public function isPublic(): bool {
        return Modifier::isPublic(this.getModifiers());
    }

    public function isPrivate(): bool {
        return Modifier::isPrivate(this.getModifiers());
    }

    public function isProtected(): bool {
        return Modifier::isProtected(this.getModifiers());
    }

    // The field's value in `instance` (any type)
    public function get(Object instance): Object {
        return __reflect_fieldGet(this, instance);
    }

    public function set(Object instance, Object value): void {
        __reflect_fieldSet(this, instance, value);
    }

    // The value as int (pass the instance's native handle, or 0 for a static field)
    public function getInt(int instanceHandle): int {
        if (this.isStatic()) {
            return __reflect_getStaticFieldValue(this._classHandle, this._nativeHandle);
        }
        return __reflect_getFieldValue(instanceHandle, this._nativeHandle, this._accessible);
    }

    public function setInt(int instanceHandle, int value): void {
        if (this.isStatic()) {
            __reflect_setStaticFieldValue(this._classHandle, this._nativeHandle, value);
            return;
        }
        __reflect_setFieldValue(instanceHandle, this._nativeHandle, value, this._accessible);
    }

    // Deprecated (MYT-543): compare mirrors with == instead.
    public function getNativeHandle(): int {
        return this._nativeHandle;
    }

    // ===== MYT-108: per-field annotation reflection =====
    public function hasAnnotation(string name): bool {
        return __reflect_hasFieldAnnotation(this._nativeHandle, name);
    }

    public function getAnnotation(string name): Annotation? {
        return __reflect_getFieldAnnotationMirror(this._nativeHandle, name);
    }
}

class Method extends AccessibleObject {
    private int _nativeHandle;
    private int _classHandle;
    private string _name;

    // MYT-543: private. The engine builds the one canonical Method of each
    // method natively (this constructor does not run); repeated lookups of
    // the same method return the same object.
    private constructor(int handle, int classHandle, string name) : super() {
        this._nativeHandle = handle;
        this._classHandle = classHandle;
        this._name = name;
    }

    public function getName(): string {
        return this._name;
    }

    // MYT-546: the declared return type (`void` is a primitive Class).
    public function getReturnType(): Class {
        return __reflect_getMethodReturnTypeMirror(this._nativeHandle);
    }

    // The declared return type's canonical name ("Box<Int>", "void").
    public function getReturnTypeName(): string {
        return __reflect_getMethodReturnType(this._nativeHandle);
    }

    // MYT-546: the return type was declared `?`
    public function isReturnNullable(): bool {
        return __reflect_isMethodReturnNullable(this._nativeHandle);
    }

    // MYT-546: the declared parameter types
    public function getParameterTypes(): Class[] {
        return __reflect_getMethodParamTypesMirror(this._nativeHandle);
    }

    public function getParameterTypeNames(): string[] {
        return __reflect_getMethodParamTypes(this._nativeHandle);
    }

    public function getParameterCount(): int {
        return __reflect_getMethodParamCount(this._nativeHandle);
    }

    public function getParameterNames(): string[] {
        return __reflect_getMethodParameters(this._nativeHandle);
    }

    // MYT-546: the class (or interface) that declares the method (MYT-542:
    // the ancestor, for an inherited method reached through a subclass).
    public function getDeclaringClass(): Class {
        return __reflect_getMethodDeclaringClassMirror(this._nativeHandle);
    }

    // Deprecated (MYT-546): getDeclaringClass().
    public function getDeclaringClassHandle(): int {
        return __reflect_getMethodDeclaringClass(this._nativeHandle);
    }

    public function getModifiers(): int {
        return __reflect_getMethodModifiers(this._nativeHandle);
    }

    public function isStatic(): bool {
        return Modifier::isStatic(this.getModifiers());
    }

    public function isAbstract(): bool {
        return Modifier::isAbstract(this.getModifiers());
    }

    public function isFinal(): bool {
        return Modifier::isFinal(this.getModifiers());
    }

    public function isAsync(): bool {
        return __reflect_isMethodAsync(this._nativeHandle);
    }

    // MYT-546: generated by the compiler (equals/hashCode of a structural class)
    public function isSynthetic(): bool {
        return Modifier::isSynthetic(this.getModifiers());
    }

    public function isPublic(): bool {
        return Modifier::isPublic(this.getModifiers());
    }

    public function isPrivate(): bool {
        return Modifier::isPrivate(this.getModifiers());
    }

    public function isProtected(): bool {
        return Modifier::isProtected(this.getModifiers());
    }

    // MYT-546: the method declares its own type parameters (`<U>`)
    public function isGeneric(): bool {
        return __reflect_isMethodGeneric(this._nativeHandle);
    }

    // MYT-546: the method's own type parameters, as Class (isTypeParameter()).
    public function getTypeParameters(): Class[] {
        return __reflect_getMethodTypeParametersMirror(this._nativeHandle);
    }

    public function getTypeParameterNames(): string[] {
        return __reflect_getMethodTypeParameterNames(this._nativeHandle);
    }

    // Invoke exactly this method on `instance` with `args`; the result as
    // Object (an async method: its Promise). MYT-550: an instance method
    // dispatches on the receiver's class (an override runs); a static one
    // ignores `instance` (pass null). Arguments are converted as a compiled
    // call converts them (int to float, int to and from Int, a lambda for a
    // functional interface; null only for a `?` parameter). A null or wrong
    // receiver, a wrong argument count or an argument that does not fit
    // throws IllegalArgumentException before the method runs.
    public function invoke(Object? instance, Object[] args): Object {
        return __reflect_methodInvoke(this, instance, args);
    }

    // The class handle (for direct native invocation calls)
    public function getClassHandle(): int {
        return this._classHandle;
    }

    // Deprecated (MYT-543): compare mirrors with == instead.
    public function getNativeHandle(): int {
        return this._nativeHandle;
    }

    // ===== MYT-108: per-method annotation reflection =====
    public function hasAnnotation(string name): bool {
        return __reflect_hasMethodAnnotation(this._nativeHandle, name);
    }

    public function getAnnotation(string name): Annotation? {
        return __reflect_getMethodAnnotationMirror(this._nativeHandle, name);
    }

    // MYT-110 / MYT-546: the parameters, with their types and annotations.
    public function getParameters(): Parameter[] {
        string[] names = __reflect_getMethodParameters(this._nativeHandle);
        Class[] types = __reflect_getMethodParamTypesMirror(this._nativeHandle);
        string[] typeNames = __reflect_getMethodParamTypes(this._nativeHandle);
        bool[] nullable = __reflect_getMethodParamNullability(this._nativeHandle);
        Parameter[] result = new Parameter[names.length];
        for (int i = 0; i < names.length; i = i + 1) {
            result[i] = new Parameter(names[i], types[i], typeNames[i], nullable[i], i, this._nativeHandle, false);
        }
        return result;
    }
}

class Constructor extends AccessibleObject {
    private int _nativeHandle;
    private int _classHandle;

    // MYT-543: private. The engine builds the one canonical Constructor of
    // each constructor natively (this constructor does not run).
    private constructor(int handle, int classHandle) : super() {
        this._nativeHandle = handle;
        this._classHandle = classHandle;
    }

    // MYT-546: the class that declares the constructor
    public function getDeclaringClass(): Class {
        return __reflect_getConstructorDeclaringClassMirror(this._nativeHandle);
    }

    // Deprecated (MYT-546): getDeclaringClass().
    public function getDeclaringClassHandle(): int {
        return __reflect_getConstructorDeclaringClass(this._nativeHandle);
    }

    // MYT-546: the declared parameter types
    public function getParameterTypes(): Class[] {
        return __reflect_getConstructorParamTypesMirror(this._nativeHandle);
    }

    public function getParameterTypeNames(): string[] {
        return __reflect_getConstructorParamTypes(this._nativeHandle);
    }

    public function getParameterCount(): int {
        return __reflect_getConstructorParamCount(this._nativeHandle);
    }

    public function getParameterNames(): string[] {
        return __reflect_getConstructorParameters(this._nativeHandle);
    }

    public function getModifiers(): int {
        return __reflect_getConstructorModifiers(this._nativeHandle);
    }

    public function isPublic(): bool {
        return Modifier::isPublic(this.getModifiers());
    }

    public function isPrivate(): bool {
        return Modifier::isPrivate(this.getModifiers());
    }

    public function isProtected(): bool {
        return Modifier::isProtected(this.getModifiers());
    }

    // A new instance through exactly this constructor (MYT-551), its
    // arguments checked and converted as Method.invoke's; one looked up on a
    // closed generic (Box<Int>) makes that type. The result as Object.
    public function newInstance(Object[] args): Object {
        return __reflect_constructorNewInstance(this, args);
    }

    // The class handle (for direct native invocation calls)
    public function getClassHandle(): int {
        return this._classHandle;
    }

    // Deprecated (MYT-543): compare mirrors with == instead.
    public function getNativeHandle(): int {
        return this._nativeHandle;
    }

    // MYT-109: annotation reflection on constructors.

    public function getAnnotations(): Annotation[] {
        return __reflect_getConstructorAnnotationsMirror(this._nativeHandle);
    }

    public function getAnnotation(string annotationName): Annotation? {
        return __reflect_getConstructorAnnotationMirror(this._nativeHandle, annotationName);
    }

    public function hasAnnotation(string annotationName): bool {
        return __reflect_hasConstructorAnnotation(this._nativeHandle, annotationName);
    }

    // MYT-110 / MYT-546: the parameters, with their types and annotations.
    public function getParameters(): Parameter[] {
        string[] names = __reflect_getConstructorParameters(this._nativeHandle);
        Class[] types = __reflect_getConstructorParamTypesMirror(this._nativeHandle);
        string[] typeNames = __reflect_getConstructorParamTypes(this._nativeHandle);
        bool[] nullable = __reflect_getConstructorParamNullability(this._nativeHandle);
        Parameter[] result = new Parameter[names.length];
        for (int i = 0; i < names.length; i = i + 1) {
            result[i] = new Parameter(names[i], types[i], typeNames[i], nullable[i], i, this._nativeHandle, true);
        }
        return result;
    }
}

// A method's or constructor's parameter (built by Method/Constructor.getParameters()).
class Parameter {
    private string _name;
    private Class _type;
    private string _typeName;
    private bool _nullable;
    private int _index;
    // MYT-110: parent handle (either a method handle or a constructor
    // handle, disambiguated by _isCtor) so native annotation lookups can
    // resolve back to the declaring {Method,Constructor}Definition.
    private int _parentHandle;
    private bool _isCtor;

    public constructor(string name, Class type, string typeName, bool nullable, int index, int parentHandle,
                       bool isCtor) {
        this._name = name;
        this._type = type;
        this._typeName = typeName;
        this._nullable = nullable;
        this._index = index;
        this._parentHandle = parentHandle;
        this._isCtor = isCtor;
    }

    public function getName(): string {
        return this._name;
    }

    // MYT-546: the declared type, as Class
    public function getType(): Class {
        return this._type;
    }

    // The declared type's canonical name ("Box<Int>", "int[]", "T")
    public function getTypeName(): string {
        return this._typeName;
    }

    // MYT-546: declared `?`
    public function isNullable(): bool {
        return this._nullable;
    }

    // The parameter index (0-based)
    public function getIndex(): int {
        return this._index;
    }

    // ===== MYT-110: per-parameter annotation reflection =====
    public function hasAnnotation(string name): bool {
        if (this._isCtor) {
            return __reflect_hasConstructorParameterAnnotation(this._parentHandle, this._index, name);
        }
        return __reflect_hasMethodParameterAnnotation(this._parentHandle, this._index, name);
    }

    public function getAnnotation(string name): Annotation? {
        if (this._isCtor) {
            return __reflect_getConstructorParameterAnnotationMirror(this._parentHandle, this._index, name);
        }
        return __reflect_getMethodParameterAnnotationMirror(this._parentHandle, this._index, name);
    }

    public function getAnnotations(): Annotation[] {
        if (this._isCtor) {
            return __reflect_getConstructorParameterAnnotationsMirror(this._parentHandle, this._index);
        }
        return __reflect_getMethodParameterAnnotationsMirror(this._parentHandle, this._index);
    }
}
