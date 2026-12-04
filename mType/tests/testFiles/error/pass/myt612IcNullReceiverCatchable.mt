// MYT-612: a null receiver met on an inline-cache field path raises the
// script-level NullPointerException, as the generic path and the JIT do. It
// raised a C++ exception that a script `catch` could not see, so the catch ran
// only while the field's inline cache was cold. The receiver is a field that
// was never set; `h.inner.value++` reads it with a GET_FIELD that checks for
// null at run time.
import * from "../../lib/exceptions/Exception.mt";
import * from "../../lib/exceptions/RuntimeException.mt";
import * from "../../lib/exceptions/NullPointerException.mt";

class Box {
    public int value;
    public constructor(int v) { this.value = v; }
}

class Holder {
    public Box inner;
    public constructor() {}
    public function fill(): void { this.inner = new Box(1); }
}

function bump(Holder h): int {
    try {
        h.inner.value++;
        return h.inner.value;
    } catch (NullPointerException e) {
        return -1;
    }
}

int warm = 0;
for (int i = 0; i < 50; i = i + 1) {
    Holder h = new Holder();
    h.fill();
    warm = warm + bump(h);
}
print(warm);
print(bump(new Holder()));

int hot = 0;
for (int i = 0; i < 300; i = i + 1) {
    Holder h = new Holder();
    h.fill();
    hot = hot + bump(h);
}
print(hot);
print(bump(new Holder()));

// Expected output:
// 100
// -1
// 600
// -1
