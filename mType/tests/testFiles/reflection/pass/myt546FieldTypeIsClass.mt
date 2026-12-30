// MYT-546: Field.getType() is the declared type as a Class of the right
// kind; getTypeName() its canonical name; isNullable() the declared `?`.
// A bare type parameter is its own mirror; a type that mentions one is
// erased (`Holder<T>` to the raw Holder, `T[]` to Object[]).
import * from "../../lib/reflect/Class.mt";

interface Shape { }
class Num { }

class Holder<T> {
    public int count;
    public string label;
    public Num num;
    public Num? maybe;
    public Shape shape;
    public int[] counts;
    public Holder<Num>? nested;
    public T? item;
    public Holder<T>? self;
    public T[]? items;
}

function kindOf(Class c): string {
    if (c.isPrimitive()) { return "primitive"; }
    if (c.isArray()) { return "array"; }
    if (c.isInterface()) { return "interface"; }
    if (c.isTypeParameter()) { return "type parameter"; }
    if (c.isClosed()) { return "closed class"; }
    return "class";
}

Class holder = Class::forName("Holder");
string[] names = ["count", "label", "num", "maybe", "shape", "counts", "nested", "item", "self", "items"];
for (int i = 0; i < names.length; i = i + 1) {
    Field f = holder.getDeclaredField(names[i]);
    Class t = f.getType();
    print(names[i] + ": " + f.getTypeName() + " -> " + t.getName() + " (" + kindOf(t) + ") nullable=" + f.isNullable());
}
print("num is Num: " + (holder.getDeclaredField("num").getType() == Class::forName("Num")));
print("nested is Holder<Num>: " + (holder.getDeclaredField("nested").getType() == Class::forName("Holder<Num>")));
print("item is Holder's T: " + (holder.getDeclaredField("item").getType() == holder.getTypeParameters()[0]));

// Expected output:
// count: int -> int (primitive) nullable=false
// label: string -> string (primitive) nullable=false
// num: Num -> Num (class) nullable=false
// maybe: Num -> Num (class) nullable=true
// shape: Shape -> Shape (interface) nullable=false
// counts: int[] -> int[] (array) nullable=false
// nested: Holder<Num> -> Holder<Num> (closed class) nullable=true
// item: T -> T (type parameter) nullable=true
// self: Holder<T> -> Holder (class) nullable=true
// items: T[] -> Object[] (array) nullable=true
// num is Num: true
// nested is Holder<Num>: true
// item is Holder's T: true
