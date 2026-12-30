// MYT-656: the generic supertypes of the other kinds answer as getSuperclass()
// and getInterfaces(): an array's superclass is Object, a primitive, an
// interface, a type parameter and Object have none.
import * from "../../lib/reflect/Class.mt";

interface Shape {
    function area(): int;
}

class Box<T> {
    public constructor() {
    }
}

function describe(string label, Class type): void {
    Class? parent = type.getGenericSuperclass();
    string parentName = "null";
    if (parent != null) {
        parentName = parent.getName();
    }
    print(label + ": " + parentName + " interfaces=" + type.getGenericInterfaces().length);
}

describe("int[]", Class::forName("int[]"));
describe("int", Class::forName("int"));
describe("Object", Class::forName("Object"));
describe("Shape", Class::forName("Shape"));
describe("T", Class::forName("Box").getTypeParameters()[0]);

// Expected output:
// int[]: Object interfaces=0
// int: null interfaces=0
// Object: null interfaces=0
// Shape: null interfaces=0
// T: null interfaces=0
