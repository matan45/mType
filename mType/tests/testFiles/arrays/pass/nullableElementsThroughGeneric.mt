// MYT-749: the `T[]` of a `Box<Int?>` is an `Int?[]`, of a `Box<Int>` an `Int[]`.
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/collections/ArrayList.mt";
import * from "../../lib/collections/HashMap.mt";
import * from "../../lib/primitives/String.mt";

class Cells<T> {
    public T[] items;
    public constructor(int size) { this.items = new T[size]; }
    public function all(): T[] { return this.items; }
    public function at(int i): T { return this.items[i]; }
    public function clear(int i): void { this.items[i] = null; }
}

Cells<Int?> open = new Cells<Int?>(2);
open.items[0] = 3;
open.items[1] = null;
Int? second = open.all()[1];
print(second == null);
print(open.at(0));

Cells<Int> full = new Cells<Int>(1);
full.items[0] = 8;
print(full.all()[0] + 1);
full.clear(0);
print(full.at(0) == null);

ArrayList<Int?[]> lists = new ArrayList<Int?[]>();
lists.add([1, null]);
print(lists.get(0)[1] == null);
HashMap<String, Int?[]> named = new HashMap<String, Int?[]>();
named.put("a", new Int?[4]);
Int?[]? found = named.get("a");
print(found == null ? -1 : found.length);
