// The same slots from compiled code and warm inline caches, where one site
// meets the parent, a subclass that redeclares the field and one that does not.
class Base {
    public int n;
    public constructor(int n) { this.n = n; }
    public function get(): int { return this.n; }
    public function getBare(): int { return n; }
    public function set(int v): void { this.n = v; }
    public function step(): int { this.n += 2; n++; this.n--; return n; }
}
class Child extends Base {
    public int n;
    public constructor(int a, int b): super(a) { this.n = b; }
    public function own(): int { return this.n; }
    public function parents(): int { return super.n; }
}
class Same extends Base {
    public constructor(int a): super(a) { }
}

function drive(Base b, int v): int {
    b.set(v);
    int got = b.step();
    b.n = b.n + 1;
    b.n++;
    return got + b.get() + b.getBare() + b.n;
}

function check(): int {
    int bad = 0;
    Child child = new Child(1, 77);
    Base base = new Base(1);
    Same same = new Same(1);
    Base[] all = [child, base, same];
    for (int i = 0; i < 6000; i++) {
        int want = (i + 2) + 3 * (i + 4);
        if (drive(child, i) != want) { bad++; }
        if (drive(base, i) != want) { bad++; }
        if (drive(same, i) != want) { bad++; }
        if (child.own() != 77 || child.n != 77 || child.parents() != i + 4) { bad++; }
        all[i % 3].n = i;
        if (all[i % 3].get() != i || child.n != 77) { bad++; }
        Child fresh = new Child(i, i + 1);
        if (fresh.get() != i || fresh.own() != i + 1) { bad++; }
    }
    return bad;
}
print(check());
Child top = new Child(5, 6);
for (int i = 0; i < 6000; i++) {
    top.set(i);
    top.n = 0 - i;
}
print(top.get() + " " + top.n + " " + top.parents());
