// An int takes a JSON number that is a whole number in its range, however the
// number is written (json/error/jsonFloat*.mt has the ones that are not).
import * from "../../lib/json/Json.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/collections/ArrayList.mt";

class Counts {
    public int n;
    public float ratio;
    public int[] list;
    public Int? box;
    public ArrayList<Int>? items;
    public constructor() { this.n = 0; this.ratio = 0.0; this.list = new int[0]; }
}

function read(string text): void {
    Counts c = Json::deserializeAs(text, "Counts");
    print(c.n);
}

read("{\"n\": 3}");
read("{\"n\": 3.0}");
read("{\"n\": 1e3}");
read("{\"n\": -0.0}");
read("{\"n\": 9223372036854775807}");
read("{\"n\": -9223372036854775808}");

string items = "{\"__type\": \"ArrayList\", \"__collection\": \"list\", \"__generics\": {\"T\": \"Int\"}, \"elements\": ";
Counts good = Json::deserializeAs("{\"box\": 4.0, \"list\": [5.0], \"ratio\": 9223372036854775808, \"items\": " + items + "[6.0]}}", "Counts");
print(good.box?.getValue());
print(good.list[0]);
print(good.ratio > 9000000000000000000.0);
ArrayList<Int>? kept = good.items;
if (kept != null) { print(kept.get(0).getValue()); }
