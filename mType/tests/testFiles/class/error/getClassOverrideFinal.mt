// MYT-547: Object.getClass() is final (as in Java): every value's getClass()
// is its runtime class, so a class cannot declare its own.
import * from "../../lib/reflect/Class.mt";

class Sneaky {
    public constructor() {
    }

    public function getClass(): Class {
        return Class::forName("Object");
    }
}

print("compiled");
