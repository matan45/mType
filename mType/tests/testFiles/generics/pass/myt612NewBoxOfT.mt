// MYT-612: an object created as `new Box<T>()` in generic code records the
// type argument T stands for in that call (a generic function's, or the
// receiver's class binding), so it is a Box<Num> there. It recorded the name
// T: isClassOf answered false for every Box<...>, while casts and array stores
// let it through as unknown.
class Num { public int v; public constructor(int v) { this.v = v; } }
class Tag { public constructor() {} }

class Box<T> {
    public T value;
    public constructor(T value) { this.value = value; }
}

value class VBox<T> {
    public T value;
    public constructor(T value) { this.value = value; }
}

class Maker<T> {
    public constructor() {}
    public function make(T v): Box<T> { return new Box<T>(v); }
}

function <T> wrap(T v): Box<T> { return new Box<T>(v); }
function <T> wrapValue(T v): VBox<T> { return new VBox<T>(v); }

// An array created in generic code (`new Box<T>[n]`) keeps the name T as its
// element type, which proves nothing, so a Box<Num> may be stored in it.
function <T> fill(T v): int {
    Box<T>[] arr = new Box<T>[2];
    arr[0] = new Box<T>(v);
    arr[1] = wrap(v);
    return arr.length;
}

function kind(Object o): string {
    string text = "";
    if (o isClassOf Box<Num>) { text = text + "Box<Num>"; }
    if (o isClassOf Box<Tag>) { text = text + "Box<Tag>"; }
    if (o isClassOf VBox<Num>) { text = text + "VBox<Num>"; }
    return text;
}

Object fromFunction = wrap(new Num(1));
Object fromMethod = new Maker<Tag>().make(new Tag());
Object fromValueClass = wrapValue(new Num(2));
print(kind(fromFunction));
print(kind(fromMethod));
print(kind(fromValueClass));

Box<Num> cast = (Box<Num>) fromFunction;
print(cast.value.v);
Box<Num>[] stored = new Box<Num>[1];
stored[0] = wrap(new Num(5));
print(stored[0].value.v);
print(fill(new Num(6)));

int hits = 0;
for (int i = 0; i < 300; i = i + 1) {
    if (kind(wrap(new Num(i))) == "Box<Num>") { hits = hits + 1; }
}
print(hits);

// Expected output:
// Box<Num>
// Box<Tag>
// VBox<Num>
// 1
// 5
// 2
// 300
