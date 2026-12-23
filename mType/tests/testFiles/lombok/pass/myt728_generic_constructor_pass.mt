// MYT-728: constructors generated for a generic class, also called by the one
// of a subclass that fixes the type argument.
import * from "../../lib/primitives/Int.mt";
class Apple {
    public int grams = 4;
    public constructor() { }
}

@AllArgsConstructor @NoArgsConstructor
class Base<T> { public T? part; public T[]? more; }

@AllArgsConstructor
class Sub extends Base<Apple> { public int n; }

@Data
class Pinned<K, V> { public final K key; public V? value; }

Base<Apple> b = new Base<Apple>(new Apple(), new Apple[2]);
print(b.part != null);
print(b.more != null);
Base<Int> boxed = new Base<Int>(5, null);
Int? five = boxed.part;
if (five != null) { print(five.getValue()); }
print(boxed.more == null);
print(new Base<Apple>().part == null);
Sub s = new Sub(new Apple(), null, 3);
print(s.n);
print(s.part != null);
print(new Pinned<Apple, Int>(new Apple()).key.grams);
