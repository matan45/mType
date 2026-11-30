// MYT-600: writes to fields are type-checked; they had no check at all. `arr[i].f = v`:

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
}

Holder[] holders = new Holder[1];
holders[0] = new Holder();
holders[0].n = new Tag();
print("unreachable");
