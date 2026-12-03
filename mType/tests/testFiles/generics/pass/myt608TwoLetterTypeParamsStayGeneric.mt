// MYT-608: class-level type parameters spelled with two letters (T1, T2)
// stay type parameters in overload resolution and argument checks: they are
// declared, so no longer recognised by their length.
class Num {
    public int v;
    public constructor(int v) { this.v = v; }
}

class Tag {
    public constructor() {}
}

class Pair<T1, T2> {
    public T1 first;
    public T2 second;
    public constructor(T1 first, T2 second) { this.first = first; this.second = second; }
    public function withFirst(T1 v): Pair<T1, T2> { return new Pair<T1, T2>(v, this.second); }
    public function describe(T1 v): string { return "T1"; }
    public function describe(int v): string { return "int"; }
}

Pair<Num, Tag> p = new Pair<Num, Tag>(new Num(1), new Tag());
print(p.withFirst(new Num(5)).first.v);
print(p.describe(new Num(3)));
print(p.describe(4));

// Expected output:
// 5
// T1
// int
