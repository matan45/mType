// MYT-499: one `?` per type.
class Apple {
    public int grams;
    public constructor(int grams) { this.grams = grams; }
}
interface Sink<T> {
    function take(T x): string;
}
class OddSink implements Sink<Apple??> {
    public function take(Apple? x): string { return "odd"; }
}
print("unreachable");
