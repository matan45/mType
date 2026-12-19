// MYT-656: getGenericSuperclass() reads the declared superclass through the
// receiver's type arguments (Java's getGenericSuperclass); getSuperclass()
// stays raw. What still names a type parameter is raw (D2).
import * from "../../lib/reflect/Class.mt";

class Item {
    public constructor() {
    }
}

class Base<B> {
    public B base;

    public constructor(B base) {
        this.base = base;
    }
}

class Sub extends Base<Item> {
    public constructor() : super(new Item()) { }
}

class Mid<U> extends Base<U[]> {
    public constructor(U[] items) : super(items) { }
}

class Pair<A, C> {
    public A first;
    public C second;

    public constructor(A first, C second) {
        this.first = first;
        this.second = second;
    }
}

class P2<T> extends Pair<Item, T> {
    public constructor(Item first, T second) : super(first, second) { }
}

function nameOf(Class? type): string {
    if (type == null) {
        return "null";
    }
    return type.getName();
}

Class sub = Class::forName("Sub");
Class? generic = sub.getGenericSuperclass();
if (generic != null) {
    print("Sub: " + generic.getName() + " closed=" + generic.isClosed() + " raw=" + nameOf(sub.getSuperclass()));
    print("same as the field's declarer: " + (generic == sub.getField("base").getDeclaringClass()));
    print("same as forName: " + (generic == Class::forName("Base<Item>")));
}
print("Mid<Item>: " + nameOf(Class::forName("Mid<Item>").getGenericSuperclass()));
print("Mid: " + nameOf(Class::forName("Mid").getGenericSuperclass()));
print("P2<Item>: " + nameOf(Class::forName("P2<Item>").getGenericSuperclass()));
print("P2: " + nameOf(Class::forName("P2").getGenericSuperclass()));
print("Item: " + nameOf(Class::forName("Item").getGenericSuperclass()));
print("Item same as raw: " + (Class::forName("Item").getGenericSuperclass() == Class::forName("Item").getSuperclass()));

// Expected output:
// Sub: Base<Item> closed=true raw=Base
// same as the field's declarer: true
// same as forName: true
// Mid<Item>: Base<Item[]>
// Mid: Base
// P2<Item>: Pair<Item,Item>
// P2: Pair
// Item: Object
// Item same as raw: true
