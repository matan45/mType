// MYT-608: the ways to read a nullable field or method result without a
// check on the path itself: copy it to a local and check that, or use `?.`.
// A method declared later in the class keeps its declared `?` too.
class Box {
    public int value;
    public Box? next;
    public constructor(int value) { this.value = value; }
    public function get(): int { return this.value; }
}

class Holder {
    public Box? box;
    public constructor() {}

    public function viaLocalCopy(): int {
        Box? b = this.box;
        if (b != null) {
            return b.value;
        }
        return -1;
    }

    public function viaSafeCall(): Box? {
        return this.box?.next;
    }

    public function viaLaterMethod(): int {
        Box? found = this.find();
        if (found != null) {
            return found.value;
        }
        return -1;
    }

    public function find(): Box? {
        return this.box;
    }
}

Holder h = new Holder();
print(h.viaLocalCopy());
print(h.viaSafeCall() == null);
print(h.viaLaterMethod());
Box five = new Box(5);
five.next = new Box(6);
h.box = five;
print(h.viaLocalCopy());
Box? second = h.viaSafeCall();
if (second != null) {
    print(second.value);
}
print(h.viaLaterMethod());

// Expected output:
// -1
// true
// -1
// 5
// 6
// 5
