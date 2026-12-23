// A field declared `Box<Item>` reads its object as a Box<Item> when the JSON
// has no "__generics", at any depth and through extends clauses.
import * from "../../lib/json/Json.mt";
import * from "../../lib/reflect/Class.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";
import * from "../../lib/collections/ArrayList.mt";
import * from "../../lib/collections/HashMap.mt";
import * from "../../lib/collections/HashSet.mt";
import * from "../../lib/collections/LinkedList.mt";
import * from "../../lib/interfaces/List.mt";

class Item {
    public int n;
    public constructor(int n) { this.n = n; }
}

class Box<T> {
    public T value;
    public constructor(T value) { this.value = value; }
}

class LabelBox<U> extends Box<U> {
    public string label;
    public constructor(U value, string label) : super(value) { this.label = label; }
}

class Duo<A, B> {
    public A a;
    public B b;
    public constructor(A a, B b) { this.a = a; this.b = b; }
}

class Wrap<T> {
    public Box<T> inner;
    public Box<T>[] many;
    public Duo<Int, Box<T>> duo;
    public constructor(Box<T> inner, Box<T>[] many, Duo<Int, Box<T>> duo) {
        this.inner = inner; this.many = many; this.duo = duo;
    }
}

class ItemWrap extends Wrap<Item> {
    public constructor(Box<Item> inner, Box<Item>[] many, Duo<Int, Box<Item>> duo) : super(inner, many, duo) { }
}

class Holder {
    public Box<Item>? item;
    public Box<Box<Item>>? nested;
    public Box<int[]>? numbers;
    public Wrap<Item>? wrap;
    public ItemWrap? itemWrap;
    public Box<Item>? labeled;
    public Duo<Int, String>[]? duos;
    public ArrayList<Item>? list;
    public List<Item>? asInterface;
    public LinkedList<Box<Item>>? linked;
    public HashMap<String, Item>? map;
    public HashSet<Int>? set;
    public constructor() { }
}

function read(string field, string json): Holder {
    Holder h = Json::deserializeAs("{\"" + field + "\": " + json + "}", "Holder");
    return h;
}

string item = "{\"value\": {\"n\": 4}}";
Box<Item>? one = read("item", item).item;
if (one != null) { print(one.value.n); print(one.getClass().getName()); }

Box<Box<Item>>? nested = read("nested", "{\"value\": " + item + "}").nested;
if (nested != null) { print(nested.value.value.n); print(nested.value.getClass().getName()); }

Box<int[]>? numbers = read("numbers", "{\"value\": [1, 2]}").numbers;
if (numbers != null) { print(numbers.value.length); print(numbers.value.getClass().getName()); }

string wrap = "{\"inner\": " + item + ", \"many\": [" + item + "], \"duo\": {\"a\": 5, \"b\": " + item + "}}";
Wrap<Item>? wrapped = read("wrap", wrap).wrap;
if (wrapped != null) {
    print(wrapped.inner.value.n + wrapped.many[0].value.n + wrapped.duo.b.value.n + wrapped.duo.a.getValue());
    print(wrapped.many.getClass().getName());
    print(wrapped.duo.getClass().getName());
}
ItemWrap? itemWrap = read("itemWrap", wrap).itemWrap;
if (itemWrap != null) { print(itemWrap.inner.value.n); print(itemWrap.duo.b.getClass().getName()); }

// The class the JSON names is a generic subclass of the declared one.
Box<Item>? labeled = read("labeled", "{\"__type\": \"LabelBox\", \"label\": \"l\", \"value\": {\"n\": 6}}").labeled;
if (labeled != null) { print(labeled.value.n); print(labeled.getClass().getName()); }

// A store into the array is checked against the same type arguments.
Duo<Int, String>[]? duos = read("duos", "[{\"a\": 1, \"b\": \"x\"}, null]").duos;
if (duos != null) {
    duos[1] = new Duo<Int, String>(new Int(2), new String("y"));
    print(duos[0].b.getValue() + duos[1].b.getValue());
    print(duos[0].getClass() == duos[1].getClass());
}

string elements = "\"__collection\": \"list\", \"elements\": [{\"n\": 7}, {\"n\": 8}]}";
ArrayList<Item>? list = read("list", "{" + elements).list;
if (list != null) { print(list.get(1).n); print(list.getClass().getName()); }
List<Item>? asInterface = read("asInterface", "{\"__type\": \"ArrayList\", " + elements).asInterface;
if (asInterface != null) { print(asInterface.get(0).n); print(asInterface.getClass().getName()); }
LinkedList<Box<Item>>? linked = read("linked", "{\"__collection\": \"list\", \"elements\": [" + item + "]}").linked;
if (linked != null) { print(linked.get(0).value.n); }
HashMap<String, Item>? map = read("map", "{\"__collection\": \"map\", \"entries\": [{\"key\": \"k\", \"value\": {\"n\": 9}}]}").map;
if (map != null) { print(map.get(new String("k")).n); }
HashSet<Int>? set = read("set", "{\"__collection\": \"set\", \"elements\": [1, 2]}").set;
if (set != null) { print(set.contains(new Int(2))); }

// What the script made and what it read back are of the same class.
Holder made = new Holder();
made.nested = new Box<Box<Item>>(new Box<Item>(new Item(1)));
Holder copy = Json::deserializeAs(Json::serialize(made), "Holder");
print(copy.nested?.getClass() == made.nested?.getClass());

// The type arguments can be written in the class name too.
Box<Item> top = Json::deserializeAs(item, "Box<Item>");
print(top.value.n);
Box<Item> named = Json::deserialize("{\"__type\": \"Box<Item>\", \"value\": {\"n\": 5}}");
print(named.value.n);
