// A for-each over an ArrayList variable runs the iterator() of the object it
// holds. The loop indexed the list's array whatever the class, so an overriding
// iterator() was skipped.
import * from "../../lib/collections/ArrayList.mt";
import * from "../../lib/iterators/ListIterator.mt";
import * from "../../lib/Iterator.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";

class Backwards<T> implements Iterator<T> {
    private ArrayList<T> list;
    private int at;
    public static int closed = 0;
    public constructor(ArrayList<T> list) { this.list = list; this.at = list.size(); }
    public function hasNext(): bool { return this.at > 0; }
    public function next(): T { this.at = this.at - 1; return this.list.get(this.at); }
    public function close(): void { Backwards::closed = Backwards::closed + 1; }
}

class Reversed<T> extends ArrayList<T> {
    public constructor() : super() {}
    public function iterator(): Iterator<T> { return new Backwards<T>(this); }
}
class ReversedToo extends Reversed<Int> { public constructor() : super() {} }
class Plain extends ArrayList<Int> { public constructor() : super() {} }

// Never ends by itself, and has no elements of its own.
class Counting implements Iterator<Int> {
    private int n;
    public constructor() { this.n = 0; }
    public function hasNext(): bool { return true; }
    public function next(): Int { this.n = this.n + 1; return new Int(this.n); }
    public function close(): void {}
}
class Endless extends ArrayList<Int> {
    public constructor() : super() {}
    public function iterator(): Iterator<Int> { return new Counting(); }
}

class Holder {
    public ArrayList<Int> items;
    public constructor(ArrayList<Int> items) { this.items = items; }
    public function show(): string {
        string out = "";
        for (Int x : this.items) { out = out + x + " "; }
        return out;
    }
}

function fill(ArrayList<Int> list): ArrayList<Int> {
    for (int i = 1; i <= 5; i++) { list.add(new Int(i)); }
    return list;
}
function show(ArrayList<Int> list): string {
    string out = "";
    for (Int x : list) { out = out + x + " "; }
    return out;
}
// The digits in order, so a wrong order is seen.
function digits(ArrayList<Int> list): int {
    int n = 0;
    for (Int x : list) {
        if (x.getValue() == 3) { continue; }
        n = n * 10 + x.getValue();
    }
    return n;
}
function firstAbove(ArrayList<Int> list, int limit): int {
    for (Int x : list) { if (x.getValue() > limit) { return x.getValue(); } }
    return -1;
}

ArrayList<Int> plain = fill(new ArrayList<Int>());
ArrayList<Int> child = fill(new Plain());
ArrayList<Int> reversed = fill(new Reversed<Int>());
ArrayList<Int> reversedToo = fill(new ReversedToo());
print("list: " + show(plain));
print("subclass that keeps iterator(): " + show(child));
print("overridden: " + show(reversed));
print("inherited override: " + show(reversedToo));
print("closed: " + Backwards::closed);
print("field: " + new Holder(reversed).show());
print("empty: [" + show(new Reversed<Int>()) + "]");

int taken = 0;
for (Int x : reversed) {
    if (x.getValue() == 2) { break; }
    taken = taken * 10 + x.getValue();
}
print("break: " + taken + " closed: " + Backwards::closed);

ArrayList<Int> endless = new Endless();
print("no elements of its own: " + firstAbove(endless, 100));

string pairs = "";
for (Int x : reversed) { for (Int y : plain) { if (y.getValue() < 3) { pairs = pairs + x + y + " "; } } }
print("nested: " + pairs);

// Compiled code, with both kinds of list at one loop.
int wrong = 0;
for (int i = 0; i < 20000; i++) {
    if (digits(plain) != 1245) { wrong++; }
    if (digits(reversed) != 5421) { wrong++; }
    if (digits(child) != 1245) { wrong++; }
}
print("wrong: " + wrong);

int sum = 0;
ArrayList<Int> many = new Reversed<Int>();
for (int i = 0; i < 50000; i++) { many.add(new Int(i % 7)); }
for (Int x : many) { sum = sum * 3 % 1000003 + x.getValue(); }
print("long loop: " + sum);
int expected = 0;
for (int i = 49999; i >= 0; i--) { expected = expected * 3 % 1000003 + i % 7; }
print("expected: " + expected);
