// MYT-559 error: a field name declared in a superclass (int) and a subclass
// (string). Deserializing writes the subclass's field, then converts the same
// value again with the superclass's type, which fails. Pins today's behaviour
// (see json/pass/deserializeShadowedField.mt; MYT-661).

import * from "../../lib/json/Json.mt";

class Parent {
    public int x;
    public constructor() { this.x = 1; }
}

class Child extends Parent {
    public string x;
    public constructor() : super() { this.x = "a"; }
}

Child c = Json::deserializeAs("{\"x\": \"hello\"}", "Child");
print(c.x);
