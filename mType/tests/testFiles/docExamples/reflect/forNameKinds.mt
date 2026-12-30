import * from "../../lib/reflect/Class.mt";
import * from "../../lib/primitives/Int.mt";

interface Drawable {
    function draw(): int;
}

class Holder<T> {
    public T item;

    public constructor(T item) {
        this.item = item;
    }
}

Class open = Class::forName("Holder");
Class closed = Class::forName("Holder<Int>");
print(open.getName() + " generic=" + open.isGeneric() + " closed=" + open.isClosed());  // Holder generic=true closed=false
print(closed.getName() + " closed=" + closed.isClosed());                               // Holder<Int> closed=true
print(Class::forName("Drawable").isInterface());                                        // true
print(Class::forName("int").isPrimitive());                                             // true
Class? element = Class::forName("int[]").getComponentType();                          // null for a non-array
if (element != null) {
    print(element.getName());                                                           // int
}
