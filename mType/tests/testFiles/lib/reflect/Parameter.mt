// Parameter.mt - Method/Constructor parameter information
// Part of the mType reflection API

import * from "Annotation.mt";
import * from "../exceptions/IllegalArgumentException.mt";

class Parameter {
    private string _name;
    private string _typeName;
    private int _index;
    // MYT-110: parent handle (either a method handle or a constructor
    // handle, disambiguated by _isCtor) so native annotation lookups can
    // resolve back to the declaring {Method,Constructor}Definition.
    private int _parentHandle;
    private bool _isCtor;

    public constructor(string name, string typeName, int index, int parentHandle, bool isCtor) {
        this._name = name;
        this._typeName = typeName;
        this._index = index;
        this._parentHandle = parentHandle;
        this._isCtor = isCtor;
    }

    // Get the parameter name
    public function getName(): string {
        return this._name;
    }

    // Get the parameter type name
    public function getTypeName(): string {
        return this._typeName;
    }

    // Get the parameter index (0-based)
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
