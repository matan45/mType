// MYT-735: an interface parameter of a non-null type argument takes no null.
class Apple {
    public int grams;
    public constructor(int grams) { this.grams = grams; }
}
interface Sink<T> { function take(T item): void; }
class DropSink<T> implements Sink<T> {
    public constructor() {}
    public function take(T item): void {}
}
Sink<Apple> s = new DropSink<Apple>();
Apple? maybe = null;
s.take(maybe);
