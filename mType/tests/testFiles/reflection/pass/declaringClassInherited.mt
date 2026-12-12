// MYT-538 canary for MYT-542: the declaring class of an inherited member is
// the parent that declares it. Today the declaring-class natives return the
// class the member was looked up on, so both lines print ChildCar.
// (__reflect_getName is used because Method/Field have no getDeclaringClass()
// returning a Class yet; MYT-546 adds the Class-typed accessors.)
import * from "../../lib/reflect/Class.mt";

class ParentVehicle {
    public int wheels;

    public constructor() {
        this.wheels = 4;
    }

    public function start(): void { }
}

class ChildCar extends ParentVehicle {
    public constructor() : super() { }

    public function honk(): void { }
}

Class child = Class::forName("ChildCar");
Method m = child.getMethod("start", 0);
print("method declaring: " + __reflect_getName(m.getDeclaringClassHandle()));
Field f = child.getField("wheels");
print("field declaring: " + __reflect_getName(f.getDeclaringClassHandle()));

// Expected output:
// method declaring: ParentVehicle
// field declaring: ParentVehicle
