// Every name a bound may use: a class declared later, an import alias, another
// type parameter, a built-in type.
import { Int as N } from "../../lib/primitives/Int.mt";
import { Comparable } from "../../lib/interfaces/Comparable.mt";

class Later<T extends Fruit, U extends T> {
    public constructor() { }
    public function <V extends U> first(V value): string { return value.name(); }
}
class Any<T extends Object> { public constructor() { } }
class Waits<T extends Promise<Fruit>> { public constructor() { } }
class Numbers<T extends N> { public constructor() { } }
interface Sorter<T extends Comparable<T>> { function top(T a, T b): T; }
function <A extends Fruit, B extends Basket<A>> count(B basket): int { return basket.size; }

class Fruit {
    public constructor() { }
    public function name(): string { return "fruit"; }
}
class Apple extends Fruit {
    public constructor() : super() { }
    public function name(): string { return "apple"; }
}
class Basket<T> {
    public int size = 3;
    public constructor() { }
}

print(new Later<Fruit, Fruit>().first<Fruit>(new Fruit()));
print(new Later<Fruit, Apple>().first<Apple>(new Apple()));
print(count<Apple, Basket<Apple>>(new Basket<Apple>()));
Any<Fruit> any = new Any<Fruit>();
Numbers<N> numbers = new Numbers<N>();
print(any != null && numbers != null);
