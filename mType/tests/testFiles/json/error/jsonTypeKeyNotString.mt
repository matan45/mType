import * from "../../lib/json/Json.mt";
// "__type" is read as a class name: a number there used to end in
// "bad variant access".
class Item { public int n; public constructor() { this.n = 0; } }
class Holder { public Item item; public constructor() { } }

Holder h = Json::deserializeAs("{\"item\": {\"__type\": 5}}", "Holder");
print(h.item.n);
