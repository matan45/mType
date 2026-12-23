// MYT-559 / MYT-661: a field name declared in a superclass (int) and a
// subclass (string). The subclass's field takes the value; it is not
// converted again with the superclass's type, whose field gets its default.
import * from "../../lib/json/Json.mt";

class Parent {
    public int x;
    public constructor() { this.x = 1; }
    public function parentX(): int { return this.x; }
}

class Child extends Parent {
    public string x;
    public constructor() : super() { this.x = "a"; }
}

Child c = Json::deserializeAs("{\"x\": \"hello\"}", "Child");
print(c.x);
print(c.parentX());
