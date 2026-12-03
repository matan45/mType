// MYT-610: a raw target still matches by name anywhere among the receiver's
// supertypes (type erasure), through classes and interface `extends`, while a
// parameterized target compares the projected type arguments.
class Num {
    public int v;
    public constructor(int v) { this.v = v; }
}

class Tag {
    public constructor() {}
}

interface Coll<E> {
    function size(): int;
}

interface Lst<E> extends Coll<E> {
    function first(): E;
}

class AL<E> implements Lst<E> {
    public E only;
    public constructor(E only) { this.only = only; }
    public function size(): int { return 1; }
    public function first(): E { return this.only; }
}

AL<Num> al = new AL<Num>(new Num(1));
print(al isClassOf Coll);
print(al isClassOf Lst);
print(al isClassOf AL);
print(al isClassOf Coll<Num>);
print(al isClassOf Coll<Tag>);

// Expected output:
// true
// true
// true
// true
// false
