// MYT-542: an inherited static method reached through a subclass is invoked
// on the class that declares it: the Method looked up through the subclass is
// the declaring class's (MYT-550: Method.invoke(null, args); MYT-555 removed
// the raw static-invoke native this used to call).
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/reflect/Class.mt";

class Base {
    public constructor() {
    }

    public static function twice(int x): int {
        return x * 2;
    }
}

class Child extends Base {
    public constructor() : super() {
    }
}

Class child = Class::forName("Child");
Method twice = child.getMethod("twice", 1);
print("declared by: " + twice.getDeclaringClass().getName());

Object[] args = new Object[1];
args[0] = new Int(21);
int viaChild = (int) twice.invoke(null, args);
print("via subclass: " + viaChild);

Class base = Class::forName("Base");
int viaBase = (int) base.getMethod("twice", 1).invoke(null, args);
print("via declaring class: " + viaBase);

// Expected output:
// declared by: Base
// via subclass: 42
// via declaring class: 42
