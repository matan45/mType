import * from "../../lib/json/Json.mt";
import * from "../../lib/exceptions/RuntimeException.mt";
import * from "../../lib/collections/ArrayList.mt";
import * from "../../lib/collections/HashMap.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";
// The keys the serializer writes ("__type", "__collection", "elements",
// "entries") with values of another type: the error names the key. It was
// "bad variant access".
class Item { public int n; public constructor() { this.n = 0; } }
class Holder { public Item item; public ArrayList<Int> list; public HashMap<String, Int> map; public constructor() { } }

function show(string json, string type): void {
    try { Object read = Json::deserializeAs(json, type); print(read == null); }
    catch (RuntimeException e) { print(e.getMessage()); }
}

show("{\"item\": {\"__type\": 5}}", "Holder");
show("{\"list\": {\"__type\": \"ArrayList\", \"__collection\": 5}}", "Holder");
show("{\"list\": {\"__type\": \"ArrayList\", \"__collection\": \"list\", \"elements\": 5}}", "Holder");
show("{\"list\": {\"__type\": \"ArrayList\", \"__collection\": \"bag\"}}", "Holder");
show("{\"map\": {\"__type\": \"HashMap\", \"__collection\": \"map\", \"entries\": \"x\"}}", "Holder");
show("{\"map\": {\"__type\": \"HashMap\", \"__collection\": \"map\", \"entries\": [7]}}", "Holder");
show("{\"map\": {\"__type\": \"HashMap\", \"__collection\": \"map\", \"entries\": [{\"value\": 7}]}}", "Holder");
try { Object _o = Json::deserialize("{\"__type\": null}"); print("no error"); }
catch (RuntimeException e) { print(e.getMessage()); }
