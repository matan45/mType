// Constructor.mt - Constructor reflection wrapper
// Part of the mType reflection API
//
// NAMES THE RUNTIME READS (MYT-569): pinned in mType/constants/StdlibContract.hpp
// (constants::stdlib::reflect). MYT-543: the engine builds this class's
// canonical instances natively and writes these fields by slot. Rename here
// and there together, or the stdlibContractNames test in CollectionsTestSuite
// fails.
//   class: Constructor   fields: _nativeHandle, _classHandle (+ _accessible, AccessibleObject.mt)

import * from "AccessibleObject.mt";
import * from "Modifier.mt";
import * from "Annotation.mt";
import * from "Parameter.mt";
import * from "../exceptions/IllegalAccessException.mt";
import * from "../exceptions/InstantiationException.mt";
import * from "../exceptions/IllegalArgumentException.mt";

class Constructor extends AccessibleObject {
    private int _nativeHandle;
    private int _classHandle;

    // MYT-543: private. The engine builds the one canonical Constructor of
    // each constructor natively (this constructor does not run).
    private constructor(int handle, int classHandle) : super() {
        this._nativeHandle = handle;
        this._classHandle = classHandle;
    }

    // Get the handle of the class that declares this constructor (MYT-542)
    public function getDeclaringClassHandle(): int {
        return __reflect_getConstructorDeclaringClass(this._nativeHandle);
    }

    // Get parameter types as string array
    public function getParameterTypes(): string[] {
        return __reflect_getConstructorParamTypes(this._nativeHandle);
    }

    // Get parameter count
    public function getParameterCount(): int {
        return __reflect_getConstructorParamCount(this._nativeHandle);
    }

    // Get parameter names
    public function getParameterNames(): string[] {
        return __reflect_getConstructorParameters(this._nativeHandle);
    }

    // Get modifier flags
    public function getModifiers(): int {
        return __reflect_getConstructorModifiers(this._nativeHandle);
    }

    // Check if constructor is public
    public function isPublic(): bool {
        return Modifier::isPublic(this.getModifiers());
    }

    // Check if constructor is private
    public function isPrivate(): bool {
        return Modifier::isPrivate(this.getModifiers());
    }

    // Check if constructor is protected
    public function isProtected(): bool {
        return Modifier::isProtected(this.getModifiers());
    }

    // Create a new instance using this constructor with arguments
    // Returns the newly created object as Object
    public function newInstance(Object[] args): Object {
        return __reflect_constructorNewInstance(this, args);
    }

    // Get the class handle (for direct native invocation calls)
    public function getClassHandle(): int {
        return this._classHandle;
    }

    // Deprecated (MYT-543): compare mirrors with == instead; the raw handle
    // stays for code that still calls the int-handle natives directly.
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

    // MYT-110: Parameter[] with per-parameter annotation access.
    public function getParameters(): Parameter[] {
        string[] names = __reflect_getConstructorParameters(this._nativeHandle);
        string[] types = __reflect_getConstructorParamTypes(this._nativeHandle);
        Parameter[] result = new Parameter[names.length];
        for (int i = 0; i < names.length; i = i + 1) {
            result[i] = new Parameter(names[i], types[i], i, this._nativeHandle, true);
        }
        return result;
    }
}
