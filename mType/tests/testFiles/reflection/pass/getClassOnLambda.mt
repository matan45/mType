// MYT-538 canary for MYT-547: getClass() on a lambda returns a Class mirror
// and leaves the lambda working. Today a lambda receiver goes straight to the
// lambda call path whatever the method name, so getClass() calls the lambda
// with no arguments.
import * from "../../lib/reflect/Class.mt";

interface IntOp {
    function apply(int x): int;
}

IntOp doubler = x -> x * 2;
Object asObject = doubler;
Class c = asObject.getClass();
print("lambda getClass returned a Class: " + (c.getName() != ""));
print("apply still works: " + doubler.apply(21));

// Expected output:
// lambda getClass returned a Class: true
// apply still works: 42
