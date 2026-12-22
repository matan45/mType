// MYT-499: the sound differences stay allowed: a parameter that takes more
// than the clause asks for, and a result that promises more.
class Apple {
    public int grams;
    public constructor(int grams) { this.grams = grams; }
}
interface Sink<T> {
    function take(T x): string;
}
interface Source<T> {
    function last(): T;
}
class WideSink implements Sink<Apple> {
    public function take(Apple? x): string { return x == null ? "null" : "apple"; }
}
class SureSource implements Source<Apple?> {
    public function last(): Apple { return new Apple(5); }
}

Sink<Apple> sink = new WideSink();
print(sink.take(new Apple(1)));
Source<Apple?> source = new SureSource();
Apple? got = source.last();
if (got != null) { print(got.grams); }

// Expected output:
// apple
// 5
