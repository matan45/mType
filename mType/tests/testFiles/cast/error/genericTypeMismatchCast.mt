// Error: a cast between two instantiations of the same generic class fails:
// a Box<Int> is not a Box<String>. (MYT-611: this fixture used to fail at
// parse time on its import lines and never reached the cast.)
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";

class Box<T> {
    public T value;
    public constructor(T v) { this.value = v; }
}

Box<Int> intBox = new Box<Int>(new Int(42));
Object o = intBox;
Box<String> stringBox = (Box<String>) o;  // Error: incompatible generic types
print("unreachable");
