// MYT-499: the `[]` of the extends clause reaches the implements-check.
class Apple {
    public int grams;
    public constructor(int grams) { this.grams = grams; }
}
class Bag<T> {
    public T[] items;
    public constructor(T[] items) { this.items = items; }
}
interface Sink<T> {
    function take(T x): string;
}
interface Group<T> extends Sink<Bag<T[]>> {
}
class WrongGroup implements Group<Apple> {
    public function take(Bag<Apple> x): string { return "wrong"; }
}
print("unreachable");
