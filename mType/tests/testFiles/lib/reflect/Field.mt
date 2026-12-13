// Field.mt - Field reflection wrapper
// Part of the mType reflection API
//
// NAMES THE RUNTIME READS (MYT-569): pinned in mType/constants/StdlibContract.hpp
// (constants::stdlib::reflect). MYT-543: the engine builds this class's
// canonical instances natively and writes these fields by slot. Rename here
// and there together, or the stdlibContractNames test in CollectionsTestSuite
// fails.
//   class: Field   fields: _nativeHandle, _classHandle, _name (+ _accessible, AccessibleObject.mt)

import * from "AccessibleObject.mt";
import * from "Modifier.mt";
import * from "Annotation.mt";
import * from "../exceptions/IllegalAccessException.mt";
import * from "../exceptions/IllegalArgumentException.mt";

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

    // Get the field name
    public function getName(): string {
        return this._name;
    }

    // Get the field type as string
    public function getType(): string {
        return __reflect_getFieldType(this._nativeHandle);
    }

    // Get the handle of the class that declares this field (MYT-542: the
    // ancestor, for an inherited field reached through a subclass)
    public function getDeclaringClassHandle(): int {
        return __reflect_getFieldDeclaringClass(this._nativeHandle);
    }

    // Get modifier flags
    public function getModifiers(): int {
        return __reflect_getFieldModifiers(this._nativeHandle);
    }

    // Check if field is static
    public function isStatic(): bool {
        return Modifier::isStatic(this.getModifiers());
    }

    // Check if field is final
    public function isFinal(): bool {
        return Modifier::isFinal(this.getModifiers());
    }

    // Check if field is public
    public function isPublic(): bool {
        return Modifier::isPublic(this.getModifiers());
    }

    // Check if field is private
    public function isPrivate(): bool {
        return Modifier::isPrivate(this.getModifiers());
    }

    // Check if field is protected
    public function isProtected(): bool {
        return Modifier::isProtected(this.getModifiers());
    }

    // Get field value from an object instance
    // Returns the field value as Object (works for any type)
    public function get(Object instance): Object {
        return __reflect_fieldGet(this, instance);
    }

    // Set field value on an object instance
    public function set(Object instance, Object value): void {
        __reflect_fieldSet(this, instance, value);
    }

    // Get field value as int from instance (pass instance native handle, or 0 for static)
    public function getInt(int instanceHandle): int {
        if (this.isStatic()) {
            return __reflect_getStaticFieldValue(this._classHandle, this._nativeHandle);
        }
        return __reflect_getFieldValue(instanceHandle, this._nativeHandle, this._accessible);
    }

    // Set field value as int on instance (pass instance native handle, or 0 for static)
    public function setInt(int instanceHandle, int value): void {
        if (this.isStatic()) {
            __reflect_setStaticFieldValue(this._classHandle, this._nativeHandle, value);
            return;
        }
        __reflect_setFieldValue(instanceHandle, this._nativeHandle, value, this._accessible);
    }

    // Deprecated (MYT-543): compare mirrors with == instead; the raw handle
    // stays for code that still calls the int-handle natives directly.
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
