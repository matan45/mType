// MYT-611: reading a field through a field that was never assigned fails with
// the interpreter's error in JIT-compiled code. `read` is compiled after 300
// calls; the compiled field read used to dereference the missing receiver and
// crash the process.
class Box {
    public int value;
    public constructor(int v) { this.value = v; }
}

class Holder {
    public Box inner;
    public constructor() {}
}

function read(Holder h): int {
    return h.inner.value;
}

Holder full = new Holder();
full.inner = new Box(3);
Holder empty = new Holder();
int t = 0;
for (int i = 0; i < 300; i = i + 1) {
    t = t + read(full);
}
print(t);
print(read(empty));
