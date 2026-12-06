// MYT-630 item 1: the implements-check matches a method's own type parameters
// by position, so an implementation may use other names in its parameter and
// return types (`<A> A id(A x)` for `<T> T id(T x)`, an array, a nullable
// result, a generic argument); it compared the texts by name and rejected them
// ("has type 'A' but interface ... requires 'T'").
class Box<T> {
    public T value;
    public constructor(T value) { this.value = value; }
}
class Dog {
    public string name;
    public constructor(string name) { this.name = name; }
}

interface Ops {
    function <T> id(T x): T;
    function <T> firstOf(T[] items): T?;
    function <T> unwrap(Box<T> box): T;
}
class RenamedOps implements Ops {
    public constructor() { }
    public function <A> id(A x): A { return x; }
    public function <E> firstOf(E[] items): E? {
        if (items.length == 0) { return null; }
        return items[0];
    }
    public function <V> unwrap(Box<V> box): V { return box.value; }
}

Ops ops = new RenamedOps();
Dog d = ops.id<Dog>(new Dog("rex"));
print(d.name);
Dog[] dogs = [new Dog("a"), new Dog("b")];
Dog? first = ops.firstOf<Dog>(dogs);
if (first != null) {
    print(first.name);
}
Dog[] none = new Dog[0];
print(ops.firstOf<Dog>(none) == null);
print(ops.unwrap<Dog>(new Box<Dog>(new Dog("boxed"))).name);

// Expected output:
// rex
// a
// true
// boxed
