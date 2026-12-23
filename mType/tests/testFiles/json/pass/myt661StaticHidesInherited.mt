// MYT-661: a static field does not take the JSON value meant for the
// instance field of the same name a superclass declares ("__static" sets
// static fields).
import * from "../../lib/json/Json.mt";

class Parent {
    public int x;
    public constructor() { this.x = 10; }
    public function parentX(): int { return this.x; }
}

class Child extends Parent {
    public static int x = 5;
    public constructor() : super() { }
}

Child c = Json::deserializeAs("{\"x\": 7}", "Child");
print(Child::x);
print(c.parentX());
