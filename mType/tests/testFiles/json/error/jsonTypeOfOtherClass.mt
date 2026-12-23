import * from "../../lib/json/Json.mt";

class Cat { public string name; public constructor() { this.name = "c"; } }
class Item { public int n; public constructor() { this.n = 1; } }

class Holder {
    public Item? item;
    public constructor() { }
}

Holder h = Json::deserializeAs("{\"item\": {\"__type\": \"Cat\", \"name\": \"q\"}}", "Holder");
