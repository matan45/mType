// MYT-543: one canonical mirror per class, field, method, constructor and
// annotation. Repeated lookups, lookups through a subclass, listings and
// getSuperclass() return the same object, so == compares them. A listing of
// 16 or more members keeps identity too (it is not rebuilt element by
// element). setAccessible() is part of the shared mirror, as documented.
import * from "../../lib/reflect/Class.mt";

@Retention(RUNTIME)
annotation Marker {
    int level = 1;
}

@Marker(level = 2)
class Base {
    public int shared;
    private int secret;

    public constructor() {
        this.shared = 1;
        this.secret = 2;
    }

    public function greet(): string {
        return "base";
    }
}

class Child extends Base {
    public constructor() : super() {
    }
}

class Wide {
    public constructor() { }
    public function m0(): int { return 0; }
    public function m1(): int { return 1; }
    public function m2(): int { return 2; }
    public function m3(): int { return 3; }
    public function m4(): int { return 4; }
    public function m5(): int { return 5; }
    public function m6(): int { return 6; }
    public function m7(): int { return 7; }
    public function m8(): int { return 8; }
    public function m9(): int { return 9; }
    public function m10(): int { return 10; }
    public function m11(): int { return 11; }
    public function m12(): int { return 12; }
    public function m13(): int { return 13; }
    public function m14(): int { return 14; }
    public function m15(): int { return 15; }
    public function m16(): int { return 16; }
}

Class base = Class::forName("Base");
Class child = Class::forName("Child");

print("field repeat: " + (base.getField("shared") == base.getField("shared")));
print("field declared == public: " + (base.getDeclaredField("shared") == base.getField("shared")));
print("method repeat: " + (base.getMethod("greet", 0) == base.getMethod("greet", 0)));
print("constructor repeat: " + (base.getConstructor(0) == base.getConstructor(0)));
print("listing == lookup: " + (base.getDeclaredMethods()[0] == base.getDeclaredMethod("greet", 0)));
print("inherited via subclass: " + (child.getMethod("greet", 0) == base.getMethod("greet", 0)));
print("superclass: " + (child.getSuperclass() == base));
print("annotation repeat: " + (base.getAnnotation("Marker") == base.getAnnotation("Marker")));
print("annotation listing == lookup: " + (base.getAnnotations()[0] == base.getAnnotation("Marker")));

Class wide = Class::forName("Wide");
Method[] all = wide.getDeclaredMethods();
print("wide listing: " + all.length);
print("wide element 16 == lookup: " + (all[16] == wide.getDeclaredMethod("m16", 0)));
print("wide listing repeat: " + (wide.getDeclaredMethods()[16] == all[16]));

Field secret = base.getDeclaredField("secret");
secret.setAccessible(true);
print("setAccessible is shared: " + base.getDeclaredField("secret").isAccessible());
secret.setAccessible(false);

// Expected output:
// field repeat: true
// field declared == public: true
// method repeat: true
// constructor repeat: true
// listing == lookup: true
// inherited via subclass: true
// superclass: true
// annotation repeat: true
// annotation listing == lookup: true
// wide listing: 17
// wide element 16 == lookup: true
// wide listing repeat: true
// setAccessible is shared: true
