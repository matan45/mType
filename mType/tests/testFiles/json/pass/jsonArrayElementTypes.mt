// An array read from JSON carries its declared element type, as one made by
// the script does: isClassOf, casts, getClass and stores see the same array.
import * from "../../lib/json/Json.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/reflect/Class.mt";
import * from "../../lib/primitives/String.mt";

class Item {
    public int n;
    public constructor(int n) { this.n = n; }
}

class Duo<A, B> {
    public A a;
    public B b;
    public constructor(A a, B b) { this.a = a; this.b = b; }
}

class Bag<T> {
    public T[] values;
    public constructor(T[] values) { this.values = values; }
}

class ItemBag extends Bag<Item> {
    public constructor(Item[] values) : super(values) { }
}

class Arrays {
    public static int[] shared = [0];
    public int[] ints;
    public float[] floats;
    public bool[] bools;
    public string[] strings;
    public Int[] boxes;
    public Item[] items;
    public Object[] any;
    public Duo<Int, String>[] duos;
    public constructor() { }
}

function show(string label, Object array): void {
    print(label + " " + array.getClass().getName());
}

function sum(int[] values): int {
    int total = 0;
    for (int i = 0; i < values.length; i++) { total = total + values[i]; }
    return total;
}

Arrays r = Json::deserializeAs(
    "{\"ints\": [1, 2, 3], \"floats\": [1, 2.5], \"bools\": [true], \"strings\": [\"a\"], \"boxes\": [4, null]," +
    " \"items\": [{\"n\": 4}], \"any\": [1, \"b\", null], \"duos\": [null, null], \"__static\": {\"shared\": [7, 8]}}",
    "Arrays");
show("ints", r.ints);
show("floats", r.floats);
show("bools", r.bools);
show("strings", r.strings);
show("boxes", r.boxes);
show("items", r.items);
show("any", r.any);
show("static", Arrays::shared);

Object seen = r.ints;
print(seen isClassOf int[]);
print(seen isClassOf float[]);
int[] back = (int[]) seen;
print(back.length);
Object items = r.items;
print(items isClassOf Item[]);

// A store into the array is checked and works as in one the script made.
r.ints[1] = 20;
r.items[0] = new Item(9);
r.boxes[1] = new Int(6);
r.duos[0] = new Duo<Int, String>(new Int(1), new String("x"));
print(sum(r.ints));
print(r.items[0].n);
print(r.boxes[1].getValue());
print(r.duos[0].b.getValue());

int total = 0;
for (int round = 0; round < 3000; round++) { total = total + sum(r.ints); }
print(total);

ItemBag bag = Json::deserializeAs("{\"values\": [{\"n\": 8}]}", "ItemBag");
show("bound by extends", bag.values);
Bag<Int> ints = Json::deserializeAs("{\"__generics\": {\"T\": \"Int\"}, \"values\": [5, 7]}", "Bag");
show("bound by __generics", ints.values);

// A whole document that is an array.
int[] top = Json::deserializeAs("[3, 4]", "int[]");
show("top level", top);
print(sum(top));
Item[] people = Json::deserializeAs("[{\"n\": 5}, {\"n\": 6}]", "Item[]");
show("top level", people);
print(people[1].n);
Object[] untyped = Json::deserialize("[1, 2]");
show("untyped", untyped);
print(untyped.length);
