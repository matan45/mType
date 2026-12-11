// MYT-600: writes to fields are type-checked; they had no check at all. `super.f = v`:

class Num {
    public int v;
    public constructor(int v) { this.v = v; }
}

class Tag {
    public constructor() {}
}

class Base<T> {
    public T item;
    public constructor() {}
}

class Child extends Base<Num> {
    public constructor() : super() {}
    public function reset(): void {
        super.item = new Tag();
    }
}

print("unreachable");
