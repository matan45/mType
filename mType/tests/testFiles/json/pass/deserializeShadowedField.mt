// MYT-559: pins how deserializing treats a field name declared in both a
// superclass and a subclass. Each declaration has its own slot (MYT-212), but
// the deserializer writes by name: the subclass's slot receives the value
// (converted again with the superclass's declared type) and the superclass's
// slot stays unset (it reads null). This is today's behaviour, kept on purpose by
// MYT-559 ("behaviour unchanged"); the double write is MYT-661.

import * from "../../lib/json/Json.mt";

class Parent {
    public int x;
    public constructor() { this.x = 10; }
    public function parentX(): int { return this.x; }
}

class Child extends Parent {
    public int x;
    public constructor() : super() { this.x = 20; }
}

Child c = Json::deserializeAs("{\"x\": 7}", "Child");
print(c.x);
print(c.parentX());
print(Json::serialize(c));
