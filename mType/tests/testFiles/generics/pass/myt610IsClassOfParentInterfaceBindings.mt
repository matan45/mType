// MYT-610: an interface implemented by a generic parent class is viewed with
// the parent's type arguments, as the compiler's implements-check does
// (SupertypeProjector). NumBase extends Base<Num> and Base<U> implements
// IHolder<U>, so a NumBase is an IHolder<Num>. The runtime used to substitute
// the parent's `IHolder<U>` with the object's own (empty) bindings, so this
// was false and the cast threw; and Wrap<T> extends Base<Bx<T>> matched
// IHolder<Num> (wrong) instead of IHolder<Bx<Num>>.
class Num {
    public int v;
    public constructor(int v) { this.v = v; }
}

class Tag {
    public constructor() {}
}

interface IHolder<U> {
    function get(): U;
}

class Base<U> implements IHolder<U> {
    public U val;
    public constructor(U val) { this.val = val; }
    public function get(): U { return this.val; }
}

class Bx<T> {
    public T value;
    public constructor(T value) { this.value = value; }
}

class NumBase extends Base<Num> {
    public constructor(Num n) : super(n) {}
}

class Wrap<T> extends Base<Bx<T>> {
    public constructor(Bx<T> b) : super(b) {}
}

NumBase nb = new NumBase(new Num(4));
print(nb isClassOf IHolder<Num>);
print(nb isClassOf IHolder<Tag>);
Object o = nb;
IHolder<Num> ih = (IHolder<Num>) o;
print(ih.get().v);

Wrap<Num> wr = new Wrap<Num>(new Bx<Num>(new Num(5)));
print(wr isClassOf IHolder<Bx<Num>>);
print(wr isClassOf IHolder<Num>);
print(wr isClassOf Base<Bx<Num>>);

// Expected output:
// true
// false
// 4
// true
// false
// true
