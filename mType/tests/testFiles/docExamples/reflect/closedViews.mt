import * from "../../lib/reflect/Class.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";

class Holder<T> {
    public T item;

    public constructor(T item) {
        this.item = item;
    }

    public function swap(T next): T {
        T old = this.item;
        this.item = next;
        return old;
    }
}

class Names extends Holder<String> {
    public constructor() : super(new String("a")) { }
}

Class closed = Class::forName("Holder<Int>");
Field item = closed.getField("item");
print(item.getType().getName());                                // Int: the type argument
print(item.getDeclaringClass().getName());                      // Holder<Int>
print(item != Class::forName("Holder").getField("item"));       // true: the closed type's own
print(closed.getMethod("swap", 1).getReturnType().getName());   // Int
Field inherited = Class::forName("Names").getField("item");
print(inherited.getType().getName() + " " + inherited.getDeclaringClass().getName());   // String Holder<String>
Class? declared = Class::forName("Names").getGenericSuperclass();
if (declared != null) {
    print(declared.getName() + " " + (declared == inherited.getDeclaringClass()));     // Holder<String> true
}
Object[] args = new Object[1];
args[0] = new String("text");
try {
    closed.getMethod("swap", 1).invoke(new Holder<Int>(new Int(1)), args);
} catch (IllegalArgumentException e) {
    print(e.getMessage());   // Argument 1 of Holder<Int>.swap(Int): expected Int, got String
}
