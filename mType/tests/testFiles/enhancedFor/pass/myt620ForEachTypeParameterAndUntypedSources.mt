// MYT-620 (item 9): for-each over sources the compiler could not name.
//   1. A source typed by a type parameter with an Iterable bound iterates as
//      the bound. It was "class definition not found".
//   2. `this.all()` returning `ArrayList<T>` inside Holder<T>: the declared
//      return type says what is iterated. It was rejected as a for-each over
//      'Object'.
//   3. A value class that implements Iterable, through its own type and
//      through an interface-typed source. Both failed at run time with
//      "GET_ITERATOR requires an object instance".
//   4. A toArray() call on a receiver typed by a type parameter: the loop
//      takes whatever comes back, an array or an Iterable. It was compiled as
//      an array loop for its name, and an Iterable result failed with
//      "ARRAY_LENGTH_LOCAL: Invalid array type".
// Each function runs past the JIT thresholds, so both tiers are covered.

import * from "../../lib/primitives/Int.mt";
import * from "../../lib/collections/ArrayList.mt";
import * from "../../lib/Iterable.mt";
import * from "../../lib/Iterator.mt";

function <T extends Iterable<Int>> sumOf(T src): int {
    int sum = 0;
    for (Int v : src) { sum = sum + v.getValue(); }
    return sum;
}

class Holder<T> {
    ArrayList<T> items;
    constructor() { this.items = new ArrayList<T>(); }
    public function add(T v): void { this.items.add(v); }
    public function all(): ArrayList<T> { return this.items; }
    public function count(): int {
        int n = 0;
        for (T v : this.all()) { n = n + 1; }
        return n;
    }
}

value class Range implements Iterable<Int> {
    int n;
    constructor(int n) { this.n = n; }
    public function iterator(): Iterator<Int> {
        ArrayList<Int> xs = new ArrayList<Int>();
        for (int i = 0; i < this.n; i++) { xs.add(new Int(i)); }
        return xs.iterator();
    }
    public function toArray(): Int[] {
        Int[] out = new Int[this.n];
        for (int i = 0; i < this.n; i++) { out[i] = new Int(i); }
        return out;
    }
}

function sumRange(Range r): int {
    int sum = 0;
    for (Int v : r) { sum = sum + v.getValue(); }
    return sum;
}

function sumIterable(Iterable<Int> src): int {
    int sum = 0;
    for (Int v : src) { sum = sum + v.getValue(); }
    return sum;
}

// toArray() returns a list here and an array in ArrayList: the receiver is
// typed by a type parameter, whose bound says which.
class ListBag {
    ArrayList<Int> items;
    constructor() { this.items = new ArrayList<Int>(); this.items.add(new Int(7)); this.items.add(new Int(8)); }
    public function toArray(): ArrayList<Int> { return this.items; }
}

function <T extends ListBag> sumBagToArray(T src): int {
    int sum = 0;
    for (Int v : src.toArray()) { sum = sum + v.getValue(); }
    return sum;
}

function <T extends ArrayList<Int>> sumListToArray(T src): int {
    int sum = 0;
    for (Int v : src.toArray()) { sum = sum + v.getValue(); }
    return sum;
}

ArrayList<Int> xs = new ArrayList<Int>();
xs.add(new Int(1));
xs.add(new Int(5));
Holder<Int> holder = new Holder<Int>();
holder.add(new Int(1));
holder.add(new Int(2));
holder.add(new Int(3));
Range range = new Range(4);
ListBag bag = new ListBag();

int bounded = 0;
int viaThis = 0;
int valueClass = 0;
int valueClassViaInterface = 0;
int untypedList = 0;
int untypedArray = 0;
for (int i = 0; i < 300; i++) {
    bounded = bounded + sumOf<ArrayList<Int>>(xs);
    viaThis = viaThis + holder.count();
    valueClass = valueClass + sumRange(range);
    valueClassViaInterface = valueClassViaInterface + sumIterable(range);
    untypedList = untypedList + sumBagToArray<ListBag>(bag);
    untypedArray = untypedArray + sumListToArray<ArrayList<Int>>(xs);
}
print("bounded type parameter: " + bounded);
print("this.all() returning ArrayList<T>: " + viaThis);
print("value class: " + valueClass);
print("value class through Iterable<Int>: " + valueClassViaInterface);
print("untyped toArray() returning a list: " + untypedList);
print("untyped toArray() returning an array: " + untypedArray);

// Expected output:
// bounded type parameter: 1800
// this.all() returning ArrayList<T>: 900
// value class: 1800
// value class through Iterable<Int>: 1800
// untyped toArray() returning a list: 4500
// untyped toArray() returning an array: 1800
