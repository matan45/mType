// MYT-610: a parameterized superclass target is matched with the arguments
// the subclass passes along `extends`. NumBx extends Bx<Num>, so a NumBx is a
// Bx<Num> (and not a Bx<Tag>). The runtime used to compare the target's
// arguments with the object's own (none), so this was false; and
// Sub2<T> extends Bx<Bx<T>> matched Bx<Num> instead of Bx<Bx<Num>>.
class Num {
    public int v;
    public constructor(int v) { this.v = v; }
}

class Tag {
    public constructor() {}
}

class Bx<T> {
    public T value;
    public constructor(T value) { this.value = value; }
}

class NumBx extends Bx<Num> {
    public constructor(Num n) : super(n) {}
}

class Sub2<T> extends Bx<Bx<T>> {
    public constructor(Bx<T> b) : super(b) {}
}

NumBx nx = new NumBx(new Num(2));
print(nx isClassOf Bx<Num>);
print(nx isClassOf Bx<Tag>);
print(nx isClassOf Bx);

Sub2<Num> s2 = new Sub2<Num>(new Bx<Num>(new Num(3)));
print(s2 isClassOf Bx<Bx<Num>>);
print(s2 isClassOf Bx<Num>);

// Expected output:
// true
// false
// true
// true
// false
