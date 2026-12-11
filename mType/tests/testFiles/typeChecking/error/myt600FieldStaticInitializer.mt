// MYT-600: writes to fields are type-checked; they had no check at all. A static field initializer:

class Num {
    public int v;
    public constructor(int v) { this.v = v; }
}

class Tag {
    public constructor() {}
}

class Registry {
    public static Num shared = new Tag();
}

print("unreachable");
