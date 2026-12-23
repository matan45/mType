// MYT-559 / MYT-661: a field name declared in both a superclass and a
// subclass. Each declaration has its own slot (MYT-212); JSON has one key,
// which sets the nearest declaration. The superclass's slot gets its type's
// default, as a field the JSON leaves out does (MYT-662).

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
