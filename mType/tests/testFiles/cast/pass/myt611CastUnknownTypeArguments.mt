// MYT-611: type arguments that are not known prove no mismatch, so the cast
// falls back to the class. An object built as `new Box<T>(...)` inside generic
// code records the parameter's name, and a target written in generic code
// (`(Box<T>) o`) names the parameter.
class Num { public int n; public constructor(int n) { this.n = n; } }

class Box<T> {
    public T item;
    public constructor(T item) { this.item = item; }
}

function <T> make(T v): Box<T> {
    return new Box<T>(v);
}

function <T> rebox(Object o): Box<T> {
    return (Box<T>) o;
}

Object made = make<Num>(new Num(5));
Box<Num> a = (Box<Num>) made;
print(a.item.n);

Object plain = new Box<Num>(new Num(6));
Box<Num> b = rebox<Num>(plain);
print(b.item.n);

// Expected output:
// 5
// 6
