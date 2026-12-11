// MYT-610: run-time isClassOf and casts compare type names without
// whitespace. A nested type argument used to be spelled "Pair<Num, Tag>" by
// the runtime and "Pair<Num,Tag>" by the parser, so these were all false and
// the cast threw.
class Num {
    public int v;
    public constructor(int v) { this.v = v; }
}

class Tag {
    public constructor() {}
}

class Pair<A, B> {
    public A first;
    public B second;
    public constructor(A first, B second) { this.first = first; this.second = second; }
}

interface IHolder<U> {
    function get(): U;
}

class Holder<T> implements IHolder<T> {
    public T val;
    public constructor(T val) { this.val = val; }
    public function get(): T { return this.val; }
}

Holder<Pair<Num, Tag>> h = new Holder<Pair<Num, Tag>>(new Pair<Num, Tag>(new Num(1), new Tag()));
print(h isClassOf Holder<Pair<Num, Tag>>);
print(h isClassOf IHolder<Pair<Num, Tag>>);
print(h isClassOf IHolder<Pair<Tag, Num>>);
Object o = h;
IHolder<Pair<Num, Tag>> ih = (IHolder<Pair<Num, Tag>>) o;
print(ih.get().first.v);

// Expected output:
// true
// true
// false
// 1
