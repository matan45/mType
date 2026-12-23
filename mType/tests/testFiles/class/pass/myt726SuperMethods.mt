// MYT-726: super.m() finds the nearest ancestor that has m, and super.equals /
// hashCode / toString reach Object's own when no ancestor declares them.
class Top {
    public string name;
    public constructor(string name) { this.name = name; }
    public function greet(string to): string { return this.name + " greets " + to; }
}

class Middle<T> extends Top {
    public constructor(string name): super(name) { }
}

class Low extends Middle<Top> {
    public constructor(string name): super(name) { }
}

class Bottom extends Low {
    public constructor(string name): super(name) { }
    public function greet(string to): string { return "low: " + super.greet(to); }
    public function equals(Object other): bool { return super.equals(other); }
    public function hashCode(): int { return super.hashCode(); }
    public function toString(): string { return "[" + (super.toString() == "Bottom@" + super.hashCode()) + "]"; }
}

class Alone {
    public string s;
    public constructor(string s) { this.s = s; }
    public function equals(Object other): bool { return super.equals(other); }
    public function hashCode(): int { return super.hashCode(); }
}

print(new Bottom("Ann").greet("Bob"));
print(new Bottom("a").equals(new Bottom("a")) + " " + new Bottom("a").equals(new Bottom("b")));
print(new Bottom("a").hashCode() == new Bottom("a").hashCode());
print(new Bottom("a"));
print(new Alone("a").equals(new Alone("a")) + " " + new Alone("a").equals(new Alone("b")));

int bad = 0;
Bottom kept = new Bottom("k");
for (int i = 0; i < 5000; i++) {
    if (!kept.equals(new Bottom("k")) || kept.equals(new Bottom("j")) || kept.greet("x") != "low: k greets x") {
        bad = bad + 1;
    }
}
print(bad);
