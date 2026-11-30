// MYT-600: writes to fields are type-checked; they had no check at all. An instance field initializer:

class Num {
    public int v;
    public constructor(int v) { this.v = v; }
}

class Tag {
    public constructor() {}
}

class Holder {
    public Num n = new Tag();
    public constructor() {}
}

print("unreachable");
