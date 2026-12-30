// MYT-499: a type argument's `?` does not tell types apart: type tests, casts
// and assignments answer as they did while the clause lost it.
class Apple {
    public int grams;
    public constructor(int grams) { this.grams = grams; }
}
interface Sink<T> {
    function take(T x): string;
}
class AppleSink implements Sink<Apple?> {
    public function take(Apple? x): string { return x == null ? "null" : "apple"; }
}
class PearSink implements Sink<Apple[]> {
    public function take(Apple[] x): string { return "array " + x.length; }
}
function feed(Sink<Apple> sink): string { return sink.take(new Apple(1)); }

Object o = new AppleSink();
print(o isClassOf Sink<Apple>);
print(o isClassOf Sink);
print(o isClassOf Sink<Apple[]>);
Sink<Apple> cast = (Sink<Apple>) o;
print(cast.take(new Apple(1)));
print(feed(new AppleSink()));
Sink<Apple[]> arrays = new PearSink();
print(arrays.take(new Apple[4]));

// Expected output:
// true
// true
// false
// apple
// apple
// array 4
