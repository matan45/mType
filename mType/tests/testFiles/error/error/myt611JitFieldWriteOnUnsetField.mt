// MYT-611: writing a field through a field that was never assigned fails with
// the interpreter's error in JIT-compiled code (see the read variant).
class Box {
    public int value;
    public constructor(int v) { this.value = v; }
}

class Holder {
    public Box inner;
    public constructor() {}
}

function write(Holder h, int v): int {
    h.inner.value = v;
    return v;
}

Holder full = new Holder();
full.inner = new Box(3);
Holder empty = new Holder();
int t = 0;
for (int i = 0; i < 300; i = i + 1) {
    t = t + write(full, 2);
}
print(t);
print(write(empty, 1));
