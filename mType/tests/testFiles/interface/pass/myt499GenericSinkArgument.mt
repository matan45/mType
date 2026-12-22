// MYT-499: a generic class's nested array clause, checked at a call.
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
class BagSink<T> implements Sink<Bag<T[]>> {
    public function take(Bag<T[]> x): string { return "bags of " + x.items.length; }
}
function feed(Sink<Bag<Apple[]>> sink): string {
    return sink.take(new Bag<Apple[]>(new Apple[2][1]));
}

print(feed(new BagSink<Apple>()));

// Expected output:
// bags of 2
