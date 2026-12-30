// MYT-541: Constructor.newInstance on an abstract class throws
// InstantiationException. Before MYT-541 the reflective path had no abstract
// check at all and built an instance of the abstract class.
import * from "../../lib/reflect/Class.mt";

abstract class Shape {
    public constructor() {
    }

    abstract function area(): int;
}

class Square extends Shape {
    public constructor() : super() {
    }

    public function area(): int {
        return 4;
    }
}

Object[] noArgs = new Object[0];

try {
    Object _made = Class::forName("Shape").getConstructor(0).newInstance(noArgs);
    print("FAIL: an abstract class was instantiated");
} catch (InstantiationException e) {
    print("abstract: " + e.getMessage());
}

Object square = Class::forName("Square").getConstructor(0).newInstance(noArgs);
print("concrete subclass still instantiates: " + (square != null));

// Expected output:
// abstract: Cannot instantiate abstract class: Shape
// concrete subclass still instantiates: true
