// MYT-499: an array inside a nested type argument of an implements clause is
// part of the type: Sink<Bag<Apple[]>> asks for take(Bag<Apple[]>).
class Apple {
    public int grams;
    public constructor(int grams) { this.grams = grams; }
}
class Crate<T> {
    public T content;
    public constructor(T content) { this.content = content; }
}
interface Sink<T> {
    function take(T x): string;
}
class CrateSink implements Sink<Crate<Apple[]>> {
    public function take(Crate<Apple[]> x): string { return "apples: " + x.content.length; }
}

Sink<Crate<Apple[]>> sink = new CrateSink();
print(sink.take(new Crate<Apple[]>(new Apple[3])));

// Expected output:
// apples: 3
