// MYT-558: a closed view checks the type argument: a string passed to
// Box<Int>.set(T) is rejected with the view's signature in the message.
import * from "../../lib/primitives/String.mt";
import * from "../../lib/reflect/Class.mt";
import * from "../../lib/primitives/Int.mt";

class Box<T> {
    public T value;

    public constructor(T value) {
        this.value = value;
    }

    public function set(T value): void {
        this.value = value;
    }
}

Box<Int> box = new Box<Int>(new Int(1));
Object[] args = new Object[1];
args[0] = new String("not an Int");
Class::forName("Box<Int>").getMethod("set", 1).invoke(box, args);
print("unreachable");
