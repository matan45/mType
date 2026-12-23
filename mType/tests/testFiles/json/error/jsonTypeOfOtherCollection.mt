import * from "../../lib/json/Json.mt";
import * from "../../lib/interfaces/List.mt";
import * from "../../lib/collections/HashSet.mt";

class Cat { public string name; public constructor() { this.name = "c"; } }
class Item { public int n; public constructor() { this.n = 1; } }

class Holder {
    public List<Item>? items;
    public constructor() { }
}

Holder h = Json::deserializeAs("{\"items\": {\"__type\": \"HashSet\", \"__collection\": \"set\", \"elements\": []}}", "Holder");
