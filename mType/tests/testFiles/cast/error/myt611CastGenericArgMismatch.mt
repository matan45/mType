// MYT-611: a cast to a parameterized class checks the type arguments: a
// Box<Tag> is not a Box<Num>. The cast used to compare class names only.
class Num { public constructor() {} }
class Tag { public constructor() {} }

class Box<T> {
    public T item;
    public constructor(T item) { this.item = item; }
}

Object o = new Box<Tag>(new Tag());
print(o isClassOf Box<Num>);
Box<Num> b = (Box<Num>) o;
print("unreachable");
