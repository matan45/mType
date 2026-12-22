// MYT-499: `implements Store<Apple?>` binds T to `Apple?`, so the class takes
// and returns a nullable Apple. The `?` used to be dropped, and `Apple? last()`
// was rejected as wider than the interface's `Apple`.
class Apple {
    public int grams;
    public constructor(int grams) { this.grams = grams; }
}
interface Store<T> {
    function put(T x): string;
    function last(): T;
}
class AppleStore implements Store<Apple?> {
    private Apple? kept = null;
    public function put(Apple? x): string {
        this.kept = x;
        if (x == null) { return "nothing"; }
        return "apple of " + x.grams;
    }
    public function last(): Apple? { return this.kept; }
}

Store<Apple?> store = new AppleStore();
print(store.put(new Apple(80)));
Apple? kept = store.last();
if (kept != null) { print("kept " + kept.grams); }
print(store.put(null));
print("empty: " + (store.last() == null));

// Expected output:
// apple of 80
// kept 80
// nothing
// empty: true
