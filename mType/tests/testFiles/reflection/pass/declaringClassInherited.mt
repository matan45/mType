// MYT-538 canary for MYT-542: the declaring class of an inherited member is
// the parent that declares it. Today the declaring-class natives return the
// class the member was looked up on, so both lines print ChildCar.
// (MYT-546: getDeclaringClass() returns the Class.)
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
print("method declaring: " + m.getDeclaringClass().getName());
Field f = child.getField("wheels");
print("field declaring: " + f.getDeclaringClass().getName());

// Expected output:
// method declaring: ParentVehicle
// field declaring: ParentVehicle
