// MYT-662: the elements of an array field are converted with the declared
// element type (they used to be stored as the JSON typed them).
import * from "../../lib/json/Json.mt";
import * from "../../lib/primitives/Int.mt";

class Item {
    public int n;
    public constructor(int n) { this.n = n; }
}

class Bag<T> {
    public T[] values;
    public constructor(T[] values) { this.values = values; }
}

class ItemBag extends Bag<Item> {
    public constructor(Item[] values) : super(values) { }
}

class Record {
    public float[] ratios;
    public Item[] items;
    public int[][] grid;
    public Object[] any;
    public constructor() { }
}

Record r = Json::deserializeAs(
    "{\"ratios\": [1, 2.5], \"items\": [{\"n\": 4}, null], \"grid\": [[1, 2], [3]], \"any\": [{\"__type\": \"Int\", \"value\": 6}, null]}",
    "Record");
float half = r.ratios[0] / 2.0;
print(half + r.ratios[1]);
print(r.items[0].n);
print(r.items[1] == null);
print(r.grid[0][1] + r.grid[1][0]);
print(r.any.length);

ItemBag bag = Json::deserializeAs("{\"values\": [{\"n\": 8}]}", "ItemBag");
print(bag.values[0].n);
Bag<Int> ints = Json::deserializeAs("{\"__generics\": {\"T\": \"Int\"}, \"values\": [5, 7]}", "Bag");
print(ints.values[0].getValue() + ints.values[1].getValue());
