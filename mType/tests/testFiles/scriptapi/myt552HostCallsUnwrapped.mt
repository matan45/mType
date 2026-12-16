// MYT-552 AC7: the host's ScriptAPI calls (callMethod, callStaticMethod,
// createObject) are not reflection: with lib/reflect loaded they still get
// the exception the script threw, not an InvocationTargetException. Driven
// from C++ by ScriptApiNativeTestSuite; no top-level code.
import * from "../lib/reflect/Class.mt";
import * from "../lib/exceptions/IllegalStateException.mt";

class Myt552Thrower {
    public constructor() {
    }

    public constructor(int fail) {
        throw new IllegalStateException("from the constructor");
    }

    public function run(): void {
        throw new IllegalStateException("from a method");
    }

    public static function runStatic(): void {
        throw new IllegalStateException("from a static method");
    }
}
