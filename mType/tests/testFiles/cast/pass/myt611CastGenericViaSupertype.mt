// MYT-611: a parameterized cast succeeds when the object, seen as the target's
// class, has the target's type arguments: up and down a generic hierarchy,
// and from a non-generic class that fixes its parent's argument.
class Num { public int n; public constructor(int n) { this.n = n; } }

class Container<T> {
    public T value;
    public constructor(T v) { this.value = v; }
}

class Box<T> extends Container<T> {
    public constructor(T v): super(v) {}
}

class NumBox extends Box<Num> {
    public constructor(Num v): super(v) {}
}

Object box = new Box<Num>(new Num(1));
Container<Num> asContainer = (Container<Num>) box;
print(asContainer.value.n);
Object up = asContainer;
Box<Num> back = (Box<Num>) up;
print(back.value.n);

Object fixed = new NumBox(new Num(3));
Box<Num> viaParent = (Box<Num>) fixed;
Container<Num> viaGrandparent = (Container<Num>) fixed;
print(viaParent.value.n + viaGrandparent.value.n);
print(fixed isClassOf Box<Num>);

// Expected output:
// 1
// 1
// 6
// true
