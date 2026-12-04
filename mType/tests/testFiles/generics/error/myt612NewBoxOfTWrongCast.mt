// MYT-612: an object created as `new Box<T>()` with T = Num is a Box<Num>,
// so casting it to Box<Tag> fails. The cast passed: the recorded argument was
// the name T, which counted as unknown.
class Num { public int v; public constructor(int v) { this.v = v; } }
class Tag { public constructor() {} }

class Box<T> {
    public T value;
    public constructor(T value) { this.value = value; }
}

function <T> wrap(T v): Box<T> { return new Box<T>(v); }

Object o = wrap(new Num(1));
Box<Tag> wrong = (Box<Tag>) o;
print("unreachable");
