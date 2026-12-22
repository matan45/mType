// MYT-499: a caller holding a Store<Apple?> may pass null, so the parameter
// must accept it.
class Apple {
    public int grams;
    public constructor(int grams) { this.grams = grams; }
}
interface Sink<T> {
    function take(T x): string;
}
class PickySink implements Sink<Apple?> {
    public function take(Apple x): string { return "grams " + x.grams; }
}
print("unreachable");
