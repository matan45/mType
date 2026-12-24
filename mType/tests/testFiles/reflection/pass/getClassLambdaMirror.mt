// MYT-547: a lambda's getClass() is the one "lambda" Class, whatever
// interface it implements (isInstance tells that); it is not a primitive, and
// the lambda is not called.
import * from "../../lib/reflect/Class.mt";

interface IntOp {
    function apply(int x): int;
}

IntOp inc = x -> x + 1;
IntOp twice = x -> x * 2;
Object asObject = inc;
Class c = asObject.getClass();
print("name: " + c.getName());
print("isPrimitive: " + c.isPrimitive() + ", isArray: " + c.isArray() + ", isInterface: " + c.isInterface());
print("one mirror: " + (c == twice.getClass()) + " " + (c == inc.getClass()));
print("still callable: " + inc.apply(1) + " " + twice.apply(4));

// Expected output:
// name: lambda
// isPrimitive: false, isArray: false, isInterface: false
// one mirror: true true
// still callable: 2 8
