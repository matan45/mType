// MYT-499: Bag<Apple> is not Bag<Apple[]> (the clause used to lose the `[]`).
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
class WrongSink implements Sink<Bag<Apple[]>> {
    public function take(Bag<Apple> x): string { return "wrong"; }
}
print("unreachable");
