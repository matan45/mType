// MYT-542: an inherited static method reached through a subclass is invoked
// on the class that declares it. The static-invoke native accepts the class
// the method was looked up on (the subclass) because it is a subclass of the
// declaring class. There is no library API for static invoke yet (MYT-550), so
// the native is called directly with the Method's handles.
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
print("declared by: " + __reflect_getName(twice.getDeclaringClassHandle()));

Object[] args = new Object[1];
args[0] = 21;
int viaChild = __reflect_invokeStaticMethod(child.getNativeHandle(), twice.getNativeHandle(), args, false);
print("via subclass: " + viaChild);

Class base = Class::forName("Base");
int viaBase = __reflect_invokeStaticMethod(base.getNativeHandle(), twice.getNativeHandle(), args, false);
print("via declaring class: " + viaBase);

// Expected output:
// declared by: Base
// via subclass: 42
// via declaring class: 42
