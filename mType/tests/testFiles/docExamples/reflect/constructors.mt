import * from "../../lib/reflect/Class.mt";
import * from "../../lib/primitives/Int.mt";

class Pair<T> {
    public T first;

    public constructor(T first) {
        this.first = first;
    }
}

Constructor ctor = Class::forName("Pair<Int>").getConstructor(1);
Object[] args = new Object[1];
args[0] = new Int(7);
Object made = ctor.newInstance(args);
print(made.getClass().getName());            // Pair<Int>
print(ctor.getDeclaringClass().getName());   // Pair<Int>: the closed type
