// MYT-600: writes to fields are type-checked; they had no check at all.
// The field type is seen through the receiver: `v` of a Cell<Num> is a Num.

class Num {
    public int v;
    public constructor(int v) { this.v = v; }
}

class Tag {
    public constructor() {}
}

class Cell<T> {
    public T v;
    public constructor() {}
}

Cell<Num> c = new Cell<Num>();
c.v = new Tag();
print("unreachable");
