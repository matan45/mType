// MYT-600: writes to fields are type-checked; they had no check at all.
// An unqualified write to an inherited field. (With a generic parent such a
// write still declares a local instead, MYT-498; the check applies once it is
// a field store.)

class Num {
    public int v;
    public constructor(int v) { this.v = v; }
}

class Tag {
    public constructor() {}
}

class Base {
    public Num item;
    public constructor() {}
}

class Child extends Base {
    public constructor() : super() {}
    public function reset(): void {
        item = new Tag();
    }
}

print("unreachable");
