// MYT-542: the declaring class follows the definition, not the class the
// lookup went through: an override is declared by the subclass, an inherited
// method by the parent, a shadowing field by the subclass, an inherited field
// by the parent, a constructor by its own class.
// (__reflect_getName: Method/Field have no Class-typed getDeclaringClass()
// until MYT-546.)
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
print("override greet: " + __reflect_getName(derived.getMethod("greet", 0).getDeclaringClassHandle()));
print("inherited method: " + __reflect_getName(derived.getMethod("inherited", 0).getDeclaringClassHandle()));
print("shadowing field: " + __reflect_getName(derived.getField("shared").getDeclaringClassHandle()));
print("inherited field: " + __reflect_getName(derived.getField("baseOnly").getDeclaringClassHandle()));
print("constructor: " + __reflect_getName(derived.getConstructor(0).getDeclaringClassHandle()));

Class base = Class::forName("Base");
print("parent's own greet: " + __reflect_getName(base.getMethod("greet", 0).getDeclaringClassHandle()));

// Expected output:
// override greet: Derived
// inherited method: Base
// shadowing field: Derived
// inherited field: Base
// constructor: Derived
// parent's own greet: Base
