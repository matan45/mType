// MYT-600: writes to fields are type-checked; they had no check at all.
// An unqualified write to an inherited field. (The same write through a
// generic parent: generics/error/myt498BareWriteTypeMismatch.mt, MYT-498.)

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
