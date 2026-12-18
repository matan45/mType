// MYT-559: a field typed by a class type parameter is restored with the
// binding recorded under "__generics".

import * from "../../lib/json/Json.mt";
import * from "../../lib/primitives/Int.mt";

class Box<T> {
    public T value;
    public constructor(T val) { this.value = val; }
}

class Holder {
    public Box<Int> box;
    public constructor(Box<Int> box) { this.box = box; }
}

Holder h = new Holder(new Box<Int>(new Int(42)));
string json = Json::serialize(h);
print(json);
Holder back = Json::deserializeAs(json, "Holder");
Int v = back.box.value;
print(v.getValue() + 1);
