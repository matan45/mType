// MYT-538 canary for MYT-546: isGeneric() is true only for a method that
// declares type parameters. Today it is true for any method with a parameter
// or a return type (MethodDefinition::isGeneric checks the unified types).
import * from "../../lib/reflect/Class.mt";
import * from "../../lib/reflect/Method.mt";

class Util {
    public constructor() { }

    public function add(int a, int b): int {
        return a + b;
    }

    public static function <T> identity(T x): T {
        return x;
    }
}

Class c = Class::forName("Util");
print("add isGeneric: " + c.getDeclaredMethod("add", 2).isGeneric());
print("identity isGeneric: " + c.getDeclaredMethod("identity", 1).isGeneric());

// Expected output:
// add isGeneric: false
// identity isGeneric: true
