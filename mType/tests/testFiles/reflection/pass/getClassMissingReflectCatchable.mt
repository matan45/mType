// MYT-547: where the compiler cannot see a getClass() without lib/reflect
// (here the native it compiles to, called directly; at run time also a
// reflective call or bytecode compiled before), the failure is a catchable
// UnsupportedOperationException that names the missing import.
import * from "../../lib/exceptions/UnsupportedOperationException.mt";

try {
    Object _ignored = __reflect_getClassMirror(5);
    print("no error");
} catch (UnsupportedOperationException e) {
    print("caught: " + e.getMessage());
}

// Expected output:
// caught: reflection library class 'Class' is not loaded: import lib/reflect/Class.mt
