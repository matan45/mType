// MYT-499: the same through an interface's extends clause: Group<T> extends
// Sink<Bag<T[]>> asks a Group<Apple> for take(Bag<Apple[]>).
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
class AppleGroup implements Group<Apple> {
    public function take(Bag<Apple[]> x): string { return "rows: " + x.items.length; }
}

Group<Apple> g = new AppleGroup();
Apple[][] rows = new Apple[2][3];
print(g.take(new Bag<Apple[]>(rows)));

// Expected output:
// rows: 2
