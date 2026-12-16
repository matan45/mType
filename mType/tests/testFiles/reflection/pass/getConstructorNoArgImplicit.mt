// MYT-551: a class that declares no constructor has its implicit one, found
// with no parameter types.
import * from "../../lib/reflect/Class.mt";

class Plain {
    public int x = 2;
}

Class[] noTypes = new Class[0];
Constructor ctor = Class::forName("Plain").getConstructor(noTypes);
print("parameters: " + ctor.getParameterCount());
Object[] none = new Object[0];
Plain p = (Plain) ctor.newInstance(none);
print("x: " + p.x);

// Expected output:
// parameters: 0
// x: 2
