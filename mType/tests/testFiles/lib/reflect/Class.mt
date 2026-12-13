// Class.mt - Main reflection entry point for class introspection
// Part of the mType reflection API
//
// NAMES THE RUNTIME READS (MYT-569): pinned in mType/constants/StdlibContract.hpp
// (constants::stdlib::reflect). MYT-543: the engine builds this class's
// canonical instances natively and writes these fields by slot. Rename here
// and there together, or the stdlibContractNames test in CollectionsTestSuite
// fails.
//   class: Class   fields: _nativeHandle, _className

import * from "Modifier.mt";
import * from "Field.mt";
import * from "Method.mt";
import * from "Constructor.mt";
import * from "Annotation.mt";
import * from "../exceptions/ClassNotFoundException.mt";
import * from "../exceptions/NoSuchFieldException.mt";
import * from "../exceptions/NoSuchMethodException.mt";
import * from "../exceptions/IllegalArgumentException.mt";
import * from "../exceptions/UnsupportedOperationException.mt";

class Class {
    // Native handle to ClassDefinition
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

    // Get Class object from class name
    public static function forName(string className): Class {
        return __reflect_forNameMirror(className);
    }

    // Get the fully qualified class name.
    // For closed parameterized handles this is the canonical parameterized
    // form (e.g. "Box<Int>"); for open handles it's the raw class name.
    // Sourced from the native so nested type arguments render correctly even
    // when this Class instance was built via getTypeArguments() on a parent.
    public function getName(): string {
        return __reflect_getName(this._nativeHandle);
    }

    // Get the raw (template-level) class name, stripping any type arguments.
    // Mirrors ValueObject::getClassName() — a closed Box<Int> handle still
    // returns "Box" here. See Option A in the reflection refactor design.
    public function getRawName(): string {
        return __reflect_getRawName(this._nativeHandle);
    }

    // Get the simple class name (without package)
    public function getSimpleName(): string {
        return __reflect_getSimpleName(this._nativeHandle);
    }

    // Get the superclass Class object (or null if no parent)
    public function getSuperclass(): Class? {
        return __reflect_getSuperclassMirror(this._nativeHandle);
    }

    // Get implemented interfaces as string array
    public function getInterfaces(): string[] {
        return __reflect_getInterfaces(this._nativeHandle);
    }

    // Check if this represents an interface (currently always false for classes)
    public function isInterface(): bool {
        return __reflect_isInterface(this._nativeHandle);
    }

    // Check if class is abstract
    public function isAbstract(): bool {
        return __reflect_isAbstract(this._nativeHandle);
    }

    // Check if class is final
    public function isFinal(): bool {
        return __reflect_isFinal(this._nativeHandle);
    }

    // Check if this class is assignable from another class
    public function isAssignableFrom(Class other): bool {
        return __reflect_isAssignableFrom(this._nativeHandle, other._nativeHandle);
    }

    // Get modifier flags for this class
    public function getModifiers(): int {
        return __reflect_getClassModifiers(this._nativeHandle);
    }

    // Check if this is a generic class
    public function isGeneric(): bool {
        return __reflect_isGenericClass(this._nativeHandle);
    }

    // Get generic type parameter names
    public function getTypeParameters(): string[] {
        return __reflect_getTypeParameters(this._nativeHandle);
    }

    // Get runtime type arguments bound to a closed parameterized class.
    // For Box<Int>::forName, returns [Int::class]. For an open template
    // (Box) or a non-generic class, returns an empty array. Each element
    // is itself a fully usable Class — open or closed as appropriate for
    // nested generics like Map<String, List<Int>>.
    public function getTypeArguments(): Class[] {
        return __reflect_getTypeArgumentsMirror(this._nativeHandle);
    }

    // True if this Class represents an open generic template — either a
    // non-generic class or a generic class with no bound type arguments
    // (forName("Box") rather than forName("Box<Int>")).
    public function isOpen(): bool {
        return !this.isClosed();
    }

    // True if this Class represents a closed (fully parameterized) generic
    // type — forName("Box<Int>") is closed; forName("Box") is not.
    public function isClosed(): bool {
        return __reflect_isClosed(this._nativeHandle);
    }

    // MYT-600: true if this Class represents an array type ("Num[]", "int[][]").
    public function isArray(): bool {
        return __reflect_isArray(this._nativeHandle);
    }

    // MYT-600: the element type of an array Class ("Num[][]" -> "Num[]" -> "Num"),
    // or null when this Class is not an array. A primitive element (`int[]`)
    // throws: primitive types have no Class mirror yet.
    public function getComponentType(): Class? {
        return __reflect_getComponentTypeMirror(this._nativeHandle);
    }

    // Get a public field by name (includes inherited fields)
    public function getField(string name): Field {
        return __reflect_getFieldMirror(this._nativeHandle, name, false);
    }

    // Get a declared field by name (this class only, any access level)
    public function getDeclaredField(string name): Field {
        return __reflect_getFieldMirror(this._nativeHandle, name, true);
    }

    // Get all public fields (includes inherited)
    public function getFields(): Field[] {
        return __reflect_getFieldsMirror(this._nativeHandle, false);
    }

    // Get all declared fields (this class only, any access level)
    public function getDeclaredFields(): Field[] {
        return __reflect_getFieldsMirror(this._nativeHandle, true);
    }

    // Get a public method by name and parameter types
    public function getMethod(string name, int paramCount): Method {
        return __reflect_getMethodByArityMirror(this._nativeHandle, name, paramCount, false);
    }

    // Get a declared method by name and parameter count
    public function getDeclaredMethod(string name, int paramCount): Method {
        return __reflect_getMethodByArityMirror(this._nativeHandle, name, paramCount, true);
    }

    // Get all public methods (includes inherited)
    public function getMethods(): Method[] {
        return __reflect_getMethodsMirror(this._nativeHandle, false);
    }

    // Get all declared methods (this class only, any access level)
    public function getDeclaredMethods(): Method[] {
        return __reflect_getMethodsMirror(this._nativeHandle, true);
    }

    // Get a public constructor by parameter count
    public function getConstructor(int paramCount): Constructor {
        return __reflect_getConstructorByArityMirror(this._nativeHandle, paramCount, false);
    }

    // Get a declared constructor by parameter count
    public function getDeclaredConstructor(int paramCount): Constructor {
        return __reflect_getConstructorByArityMirror(this._nativeHandle, paramCount, true);
    }

    // Get all public constructors
    public function getConstructors(): Constructor[] {
        return __reflect_getConstructorsMirror(this._nativeHandle, false);
    }

    // Get all declared constructors (any access level)
    public function getDeclaredConstructors(): Constructor[] {
        return __reflect_getConstructorsMirror(this._nativeHandle, true);
    }

    // Get all annotations on this class
    public function getAnnotations(): Annotation[] {
        return __reflect_getClassAnnotationsMirror(this._nativeHandle);
    }

    // Get a specific annotation by name
    public function getAnnotation(string name): Annotation? {
        return __reflect_getClassAnnotationMirror(this._nativeHandle, name);
    }

    // Check if class has a specific annotation
    public function hasAnnotation(string name): bool {
        return __reflect_hasClassAnnotation(this._nativeHandle, name);
    }

    // Deprecated (MYT-543): compare mirrors with == instead; the raw handle
    // stays for code that still calls the int-handle natives directly.
    public function getNativeHandle(): int {
        return this._nativeHandle;
    }
}
