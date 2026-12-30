import * from "../../lib/reflect/Class.mt";
import * from "../../lib/primitives/Int.mt";

interface Shape {
    function area(): int;
}

class Square implements Shape {
    public function area(): int {
        return 4;
    }
}

Shape s = new Square();
int[] counts = new int[3];
int n = 5;
print(s.getClass().getName());                          // Square: the runtime class
print(s.getClass() == Class::forName("Square"));        // true: one Class per type
print(counts.getClass().getName());                     // int[]
print(n.getClass().getName());                          // Int: a raw int's box class
