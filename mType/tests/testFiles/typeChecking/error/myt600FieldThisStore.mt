// MYT-600: writes to fields are type-checked; they had no check at all. `this.f = v`:

class Num {
    public int v;
    public constructor(int v) { this.v = v; }
}

class Tag {
    public constructor() {}
}

class Holder {
    public Num n;
    public constructor() {}
    public function reset(): void {
        this.n = new Tag();
    }
}

print("unreachable");
