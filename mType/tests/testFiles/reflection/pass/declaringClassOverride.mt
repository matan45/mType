// MYT-542: the declaring class follows the definition, not the class the
// lookup went through: an override is declared by the subclass, an inherited
// method by the parent, a shadowing field by the subclass, an inherited field
// by the parent, a constructor by its own class.
// (MYT-546: getDeclaringClass() returns the Class.)
import * from "../../lib/reflect/Class.mt";

class Base {
    public int shared;
    public int baseOnly;

    public constructor() {
        this.shared = 1;
        this.baseOnly = 2;
    }

    public function greet(): string {
        return "base";
    }

    public function inherited(): string {
        return "inherited";
    }
}

class Derived extends Base {
    public int shared;

    public constructor() : super() {
        this.shared = 3;
    }

    public function greet(): string {
        return "derived";
    }
}

Class derived = Class::forName("Derived");
print("override greet: " + derived.getMethod("greet", 0).getDeclaringClass().getName());
print("inherited method: " + derived.getMethod("inherited", 0).getDeclaringClass().getName());
print("shadowing field: " + derived.getField("shared").getDeclaringClass().getName());
print("inherited field: " + derived.getField("baseOnly").getDeclaringClass().getName());
print("constructor: " + derived.getConstructor(0).getDeclaringClass().getName());

Class base = Class::forName("Base");
print("parent's own greet: " + base.getMethod("greet", 0).getDeclaringClass().getName());

// Expected output:
// override greet: Derived
// inherited method: Base
// shadowing field: Derived
// inherited field: Base
// constructor: Derived
// parent's own greet: Base
