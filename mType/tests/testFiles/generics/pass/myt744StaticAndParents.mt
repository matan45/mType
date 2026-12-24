// MYT-744: what a static member of a generic class and a generic parent may use.
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/Float.mt";
import * from "../../lib/primitives/Bool.mt";
import * from "../../lib/primitives/String.mt";

class Box<T> {
    public T value;
    public static int made = 0;
    public static Box<Int>? last;

    public constructor(T value) { this.value = value; }

    // Its own type parameter.
    public static function <V> of(V value): Box<V> {
        Box::made += 1;
        return new Box<V>(value);
    }
    public static function <U> twice(U value): Box<U>[] {
        U again = value;
        return [new Box<U>(value), new Box<U>(again)];
    }
    public static function sum(Box<Int>[] boxes): int {
        int total = 0;
        for (Box<Int> box : boxes) { total += box.value.getValue(); }
        return total;
    }
    // After a static member the T of the class is there again.
    public function same(T other): bool { T own = this.value; return own == other; }
}

class IntBox extends Box<Int> {
    public constructor(int value) : super(new Int(value)) { }
}
class Named<K> extends Box<K> {
    public String name;
    public constructor(String name, K value) : super(value) { this.name = name; }
}
interface Source<T> { function get(): T; }
interface Texts extends Source<String> { }
class Hello implements Texts {
    public constructor() { }
    public function get(): String { return "hello"; }
}

print(Box::of<Int>(new Int(3)).value.getValue());
Box::last = new IntBox(4);
print(Box::sum(Box::twice<Int>(new Int(5))));
print(Box::made);
print(new Named<String>("n", "v").value.getValue());
print(new Hello().get().getValue());
Int seven = new Int(7);
print(new Box<Int>(seven).same(seven));
