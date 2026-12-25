// Class.mt - the mType reflection API: Class, Field, Method, Constructor,
// Parameter, Annotation and Library (MYT-546 / MYT-554 / MYT-556: one file, so
// members can name Class and Class can name them; an import cycle is an
// error). Field.mt, Method.mt, Constructor.mt, Parameter.mt, Annotation.mt and
// Library.mt import this file, so importing any of them still works.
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
//   class: Annotation    fields: _nativeHandle
//   class: Library       fields: _name (MYT-556: one canonical object per library name)

import * from "AccessibleObject.mt";
import * from "Modifier.mt";
import * from "../exceptions/ClassNotFoundException.mt";
import * from "../exceptions/IllegalAccessException.mt";
import * from "../exceptions/IllegalArgumentException.mt";
import * from "../exceptions/IllegalStateException.mt";
import * from "../exceptions/InstantiationException.mt";
import * from "../exceptions/InvocationTargetException.mt";
import * from "../exceptions/NoSuchFieldException.mt";
import * from "../exceptions/NoSuchMethodException.mt";
import * from "../exceptions/UnsupportedOperationException.mt";

// One Class for every type (MYT-544): classes, interfaces, arrays,
// primitives (int, float, bool, string, void, lambda), value classes and
// type parameters; the is* predicates tell them apart.
class Class {
    // MYT-555: the reflection ABI this lib/reflect is written against
    // (constants::stdlib::reflect::ABI_VERSION in the engine). The static
    // initializer asks the engine for its own: an engine and a lib/reflect
    // from different releases stop before main with a message naming both.
    public static final int REFLECT_ABI = 1;
    private static int _engineAbi = Class::requireAbi(REFLECT_ABI, __reflect_abiVersion());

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

    // MYT-555: the ABI check behind REFLECT_ABI: `actual` when it equals
    // `expected`, otherwise an IllegalStateException naming both.
    public static function requireAbi(int expected, int actual): int {
        if (expected != actual) {
            throw new IllegalStateException("lib/reflect expects reflection ABI " + expected +
                                            ", engine provides " + actual +
                                            "; use the mTypeLib release that matches this mType");
        }
        return actual;
    }

    // The canonical name: "Box<Int>" for a closed generic, "Num[]" for an
    // array, "int" for a primitive, "T" for a type parameter.
    public function getName(): string {
        return __reflect_getName(this._nativeHandle);
    }

    // MYT-546: string concatenation and print show the name.
    @Override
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

    // The superclass, or null (an interface, primitive or type parameter has none; an array's is Object).
    // Raw: `Sub extends Base<String>` gives Base (MYT-656: getGenericSuperclass gives Base<String>).
    public function getSuperclass(): Class? {
        return __reflect_getSuperclassMirror(this._nativeHandle);
    }

    // MYT-656: the superclass as declared, read through this type's type
    // arguments (Java's getGenericSuperclass): `Sub extends Base<String>`
    // gives Base<String>, ArrayList<String> gives AbstractList<String>. One
    // that still names a type parameter is raw (the open `Sub<T> extends
    // Base<T>` gives Base). The other kinds answer as getSuperclass().
    public function getGenericSuperclass(): Class? {
        return __reflect_getGenericSuperclassMirror(this._nativeHandle);
    }

    // MYT-546: the interfaces a class implements (an interface: those it
    // extends). A type argument that names a type parameter is erased:
    // `implements Comparable<T>` gives Comparable, also through a closed
    // type (MYT-656: getGenericInterfaces reads those through its arguments).
    public function getInterfaces(): Class[] {
        return __reflect_getInterfacesMirror(this._nativeHandle);
    }

    // MYT-656: the interfaces as declared, read through this type's type
    // arguments (Java's getGenericInterfaces): ArrayList<String> gives
    // [List<String>]; the open ArrayList gives [List], as getInterfaces().
    public function getGenericInterfaces(): Class[] {
        return __reflect_getGenericInterfacesMirror(this._nativeHandle);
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
    // MYT-556: the library the class or interface comes from (the main
    // program's is Library.MAIN); null for an array, a primitive or a type
    // parameter.
    public function getLibrary(): Library? {
        return __reflect_getClassLibrary(this);
    }

    // MYT-556: the file that declares the class or interface ('/'
    // separators): where it was compiled from, or for a .mtc or .mtcLib where
    // the debug locations of its code say. "" when unknown (an interface
    // without annotations from a .mtc, an array, a primitive, a type
    // parameter). A string, not string?: primitives are not nullable.
    public function getSourceFile(): string {
        return __reflect_getClassSourceFile(this);
    }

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

    // The annotations on the class or interface declaration. MYT-554: for a
    // class, also those a superclass carries whose annotation type is
    // declared @Inherited (nearest first; a class's own annotation of the
    // same type wins). Interfaces do not inherit.
    public function getAnnotations(): Annotation[] {
        return __reflect_getClassAnnotationsMirror(this._nativeHandle);
    }

    // The named annotation, own or @Inherited (as getAnnotations()); null when absent.
    public function getAnnotation(string name): Annotation? {
        return __reflect_getClassAnnotationMirror(this._nativeHandle, name);
    }

    public function hasAnnotation(string name): bool {
        return __reflect_hasClassAnnotation(this._nativeHandle, name);
    }

    // MYT-554: only the annotations on this declaration (no inherited ones).
    public function getDeclaredAnnotations(): Annotation[] {
        return __reflect_getDeclaredClassAnnotationsMirror(this._nativeHandle);
    }

    // MYT-554: the named annotation on this declaration; null when absent.
    public function getDeclaredAnnotation(string name): Annotation? {
        return __reflect_getDeclaredClassAnnotationMirror(this._nativeHandle, name);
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

    // MYT-553: the field's value, of any type. For a static field the
    // receiver is ignored (pass null); for an instance field `instance` must
    // be an instance of the declaring class (null: IllegalArgumentException).
    // A private or protected field needs setAccessible(true) first
    // (IllegalAccessException). A value-class instance can be read.
    // MYT-659: final, and the body only forwards to the native: a call on a
    // receiver typed Field compiles to the native itself (no frame for this
    // method; constants/StdlibContract.hpp reflect::FORWARDERS).
    public final function get(Object? instance): Object {
        return __reflect_fieldGet(this, instance);
    }

    // MYT-553: stores `value`, converted as an invoke argument is (int widens
    // to float, int and Int box and unbox, a lambda fits a functional
    // interface, null only for a field declared `?`); anything else is an
    // IllegalArgumentException. Receiver rules as get(). Final fields: an
    // instance final needs setAccessible(true); a static final is never
    // written (IllegalAccessException). Writing a field of a value-class
    // instance raises UnsupportedOperationException (value objects are
    // copied, so the write would be lost).
    // MYT-659: final, and the body only forwards to the native: a call on a
    // receiver typed Field compiles to the native itself (no frame for this
    // method; constants/StdlibContract.hpp reflect::FORWARDERS).
    public final function set(Object? instance, Object? value): void {
        __reflect_fieldSet(this, instance, value);
    }

    // ===== MYT-108: per-field annotation reflection =====
    public function hasAnnotation(string name): bool {
        return __reflect_hasFieldAnnotation(this._nativeHandle, name);
    }

    public function getAnnotation(string name): Annotation? {
        return __reflect_getFieldAnnotationMirror(this._nativeHandle, name);
    }

    // MYT-554: every annotation on the field, in declaration order.
    public function getAnnotations(): Annotation[] {
        return __reflect_getFieldAnnotationsMirror(this._nativeHandle);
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
    // MYT-659: final, and the body only forwards to the native: a call on a
    // receiver typed Method compiles to the native itself (no frame for this
    // method; constants/StdlibContract.hpp reflect::FORWARDERS).
    public final function invoke(Object? instance, Object?[] args): Object {
        return __reflect_methodInvoke(this, instance, args);
    }

    // ===== MYT-108: per-method annotation reflection =====
    public function hasAnnotation(string name): bool {
        return __reflect_hasMethodAnnotation(this._nativeHandle, name);
    }

    public function getAnnotation(string name): Annotation? {
        return __reflect_getMethodAnnotationMirror(this._nativeHandle, name);
    }

    // MYT-554: every annotation on the method, in declaration order (an
    // overriding method does not inherit the overridden one's).
    public function getAnnotations(): Annotation[] {
        return __reflect_getMethodAnnotationsMirror(this._nativeHandle);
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
    // MYT-659: final, and the body only forwards to the native: a call on a
    // receiver typed Constructor compiles to the native itself (no frame for this
    // method; constants/StdlibContract.hpp reflect::FORWARDERS).
    public final function newInstance(Object?[] args): Object {
        return __reflect_constructorNewInstance(this, args);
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

// MYT-554: moved here from Annotation.mt (see the header).
class Annotation {
    private int _nativeHandle;

    // MYT-543: private. The engine builds the one canonical Annotation of
    // each annotation natively (this constructor does not run).
    private constructor(int handle) {
        this._nativeHandle = handle;
    }

    // MYT-554: the annotation's name, as declared ("Tagged" for @Tagged).
    public function getName(): string {
        return __reflect_getAnnotationName(this._nativeHandle);
    }

    // Get a parameter value by key (legacy string-only accessor; preserved for back-compat)
    public function getParameter(string key): string {
        return __reflect_getAnnotationParam(this._nativeHandle, key);
    }

    // Check if annotation has a parameter
    public function hasParameter(string key): bool {
        return __reflect_hasAnnotationParam(this._nativeHandle, key);
    }

    // Get all parameter keys
    public function getParameterKeys(): string[] {
        return __reflect_getAnnotationParams(this._nativeHandle);
    }

    // ===== MYT-108: typed parameter accessors =====
    // Each typed getter throws at the native layer if the underlying value's
    // declared type does not match. Use isNull(key) to probe nullable params.

    public function getInt(string key): int {
        return __reflect_getAnnotationInt(this._nativeHandle, key);
    }

    public function getFloat(string key): float {
        return __reflect_getAnnotationFloat(this._nativeHandle, key);
    }

    public function getBool(string key): bool {
        return __reflect_getAnnotationBool(this._nativeHandle, key);
    }

    public function getString(string key): string {
        return __reflect_getAnnotationString(this._nativeHandle, key);
    }

    // MYT-554: the Class a Class-valued parameter names, resolved as
    // Class::forName resolves a name (a class, an interface, ...). An unknown
    // name raises ClassNotFoundException; a parameter that is missing or not
    // a Class raises IllegalArgumentException.
    public function getClassValue(string key): Class {
        return __reflect_getAnnotationClassValueMirror(this._nativeHandle, key);
    }

    // MYT-554: the Classes a Class[] parameter names, in order.
    public function getClassValues(string key): Class[] {
        return __reflect_getAnnotationClassValuesMirror(this._nativeHandle, key);
    }

    // The name of the class a Class-valued parameter names (as written).
    public function getClassName(string key): string {
        return __reflect_getAnnotationClass(this._nativeHandle, key);
    }

    public function getClassNames(string key): string[] {
        return __reflect_getAnnotationClassNames(this._nativeHandle, key);
    }

    // MYT-554: the annotation as an object: one public final field per
    // parameter, default values filled in, Class values as Class. Its class
    // is named after the annotation (getClass().getName()), but it is not a
    // registered class: read its fields through reflection
    // (getClass().getField(name).get(o)). The same object on every call.
    public function toObject(): Object {
        return __reflect_annotationToObject(this._nativeHandle);
    }

    public function getIntArray(string key): int[] {
        return __reflect_getAnnotationIntArray(this._nativeHandle, key);
    }

    public function getFloatArray(string key): float[] {
        return __reflect_getAnnotationFloatArray(this._nativeHandle, key);
    }

    public function getBoolArray(string key): bool[] {
        return __reflect_getAnnotationBoolArray(this._nativeHandle, key);
    }

    public function getStringArray(string key): string[] {
        return __reflect_getAnnotationStringArray(this._nativeHandle, key);
    }

    public function isNull(string key): bool {
        return __reflect_isAnnotationParamNull(this._nativeHandle, key);
    }

    // MYT-109: meta-annotations on the annotation's declaration.
    // Returns the Annotation for meta-annotation `metaName` applied to this
    // annotation's declaration (e.g. @Retention, @Target). Null when absent.
    public function getMeta(string metaName): Annotation? {
        return __reflect_getAnnotationMetaMirror(this._nativeHandle, metaName);
    }

    public function hasMeta(string metaName): bool {
        int handle = __reflect_getAnnotationMeta(this._nativeHandle, metaName);
        return handle != 0;
    }
}

// MYT-556: moved here from Library.mt (see the header). A loaded library, or
// the main program (MAIN): the unit classes are discovered by, as an assembly
// is in C#. The engine builds the one Library of each library (the
// constructor does not run), so == compares libraries. A Library kept after
// its library is unloaded (or the program rebuilt) throws
// IllegalStateException when asked for its classes; loading the library
// again gives a new Library.
class Library {
    // The pseudo-library of the main program: what was compiled from source
    // or run from a .mtc, with the stdlib classes it imports and Object.
    public static final string MAIN = "<main>";

    private string _name;

    private constructor(string name) {
        this._name = name;
    }

    // Load a .mtcLib library at runtime by file path.
    // Loads the libraries it depends on first; the static initializers of all of them run.
    // Throws a RuntimeException, with nothing loaded, if the file or a dependency is missing or one of them fails.
    public static function load(string path): void {
        loadLibrary(path);
    }

    // Unload a previously loaded library by name: removes the classes,
    // interfaces and functions it registered (MYT-556: not the bundled ones
    // another program registered first). Throws if the library is not loaded
    // or another loaded library depends on it; MAIN cannot be unloaded
    // (IllegalArgumentException).
    public static function unload(string name): void {
        if (name == Library::MAIN) {
            throw new IllegalArgumentException("Library.unload: the main program cannot be unloaded");
        }
        unloadLibrary(name);
    }

    // The main program first, then every loaded library by name.
    public static function getLoaded(): Library[] {
        return __reflect_getLoadedLibraries();
    }

    // Every class of the program that carries the annotation `name`, by
    // name (as hasAnnotation: an @Inherited one of a superclass counts).
    public static function findClassesWithAnnotation(string name): Class[] {
        return __reflect_findClassesWithAnnotation(name);
    }

    // The library's name (MAIN for the main program).
    public function getName(): string {
        return this._name;
    }

    public function isMainProgram(): bool {
        return this._name == Library::MAIN;
    }

    // Its classes, by name; compiler-internal classes are left out.
    public function getClasses(): Class[] {
        return __reflect_getLibraryClasses(this);
    }

    // Its interfaces, by name.
    public function getInterfaces(): Class[] {
        return __reflect_getLibraryInterfaces(this);
    }

    // Its classes that carry the annotation `name`, by name.
    public function getClassesWithAnnotation(string name): Class[] {
        return __reflect_getLibraryClassesWithAnnotation(this, name);
    }

    @Override
    public function toString(): string {
        return this._name;
    }
}
