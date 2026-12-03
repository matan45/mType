// MYT-610: a non-literal field initializer (a call, an array, an object)
// runs once per instance, in the constructor's bytecode. The trivial fast path
// used to skip it: the id stayed 0, the array and the object null.
class Tag {
    public constructor() {}
}

class Counter {
    public static int calls = 0;
    public static function next(): int {
        Counter::calls = Counter::calls + 1;
        return Counter::calls;
    }
}

class Item {
    public int id = Counter::next();
    public int[] slots = new int[3];
    public Tag tag = new Tag();
    public int k;
    public constructor(int k) {}
}

function make(int i): int {
    return new Item(i).id;
}

Item a = new Item(5);
print(a.id);
print(a.slots.length);
print(a.tag == null);
print(a.k);
print(new Item(6).id);
int s = 0;
for (int i = 0; i < 200; i = i + 1) {
    s = s + make(i);
}
print(s);
int t = 0;
for (int i = 0; i < 3000; i = i + 1) {
    t = t + new Item(i).slots.length;
}
print(t);
print(Counter::calls);

// Expected output:
// 1
// 3
// false
// 5
// 2
// 20500
// 9000
// 3202
