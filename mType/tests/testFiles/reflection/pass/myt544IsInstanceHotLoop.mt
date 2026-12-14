// MYT-544: isInstance / isAssignableFrom on every kind, in a loop hot enough
// for the JIT and OSR, with mirror identity checked on each pass: value
// objects, a class instance (possibly stack-promoted), an interface, arrays.
import * from "../../lib/reflect/Class.mt";

value class Vec {
    public int x;
    public constructor(int x) {
        this.x = x;
    }
}

interface Walker { }
class Dog implements Walker {
    public int legs = 4;
}

Class vecType = Class::forName("Vec");
Class walker = Class::forName("Walker");
Class dogs = Class::forName("Dog[]");
int hits = 0;
int same = 0;
for (int i = 0; i < 20000; i = i + 1) {
    Vec v = new Vec(i);
    Dog d = new Dog();
    if (vecType.isInstance(v)) { hits = hits + 1; }
    if (walker.isInstance(d)) { hits = hits + 1; }
    if (walker.isAssignableFrom(Class::forName("Dog"))) { hits = hits + 1; }
    if (!walker.isInstance(v)) { hits = hits + 1; }
    if (Class::forName("Object").isAssignableFrom(dogs)) { hits = hits + 1; }
    if (Class::forName("Vec") == vecType && Class::forName("int") == Class::forName("int")) { same = same + 1; }
}
print("hits: " + hits);
print("same: " + same);

// Expected output:
// hits: 100000
// same: 20000
