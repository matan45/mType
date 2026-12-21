// MYT-498: a subclass of a generic parent that declares equals and hashCode
// must declare both too (MYT-274), as with a plain parent. The parent was not
// found, so structural-equality synthesis gave the subclass an equals over
// its own fields that ignored the parent's.
class Tag { }

class Base<T> {
    public int p;
    public constructor(int p) { this.p = p; }
    public function equals(Object o): bool { return true; }
    public function hashCode(): int { return 1; }
}

class Sub extends Base<Tag> {
    public int q;
    public constructor(int p, int q): super(p) { this.q = q; }
}

print(new Sub(1, 9).equals(new Sub(1, 8)));
