// MYT-610: a field read straight off a temporary object (`new Item(i).slots`)
// replaces the temporary in its stack slot with the field's value. The slot
// held the object's last reference, and the assignment released it before
// copying the field, so JIT code (a compiled function or an OSR loop) read a
// freed array, object or string and crashed; primitive fields only read
// freed memory by luck. Classes with field initializers or constructor
// bodies hit this path once their constructors stopped being skipped.
class Box {
    public int v;
    public constructor(int v) { this.v = v + 0; }
}

class Item {
    public int[] slots = new int[3];
    public Box box;
    public string name = "item";
    public bool on = true;
    public int k;
    public constructor(int k) { this.box = new Box(k); }
}

function slotsOf(int i): int {
    return new Item(i).slots.length;
}

function boxOf(int i): int {
    return new Item(i).box.v;
}

int a = 0;
for (int i = 0; i < 300; i = i + 1) {
    a = a + slotsOf(i) + boxOf(i);
}
print(a);
int b = 0;
for (int i = 0; i < 3000; i = i + 1) {
    b = b + new Item(i).slots.length;
}
print(b);
int c = 0;
for (int i = 0; i < 3000; i = i + 1) {
    c = c + new Item(i).box.v;
}
print(c);
int d = 0;
for (int i = 0; i < 3000; i = i + 1) {
    if (new Item(i).name == "item") {
        d = d + 1;
    }
}
print(d);
int e = 0;
for (int i = 0; i < 3000; i = i + 1) {
    if (new Item(i).on) {
        e = e + 1;
    }
}
print(e);
int f = 0;
for (int i = 0; i < 3000; i = i + 1) {
    f = f + new Item(i).k;
}
print(f);

// Expected output:
// 45750
// 9000
// 4498500
// 3000
// 3000
// 4498500
