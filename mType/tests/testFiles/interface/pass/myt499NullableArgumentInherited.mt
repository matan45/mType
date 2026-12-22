// MYT-499: the implementation comes from a generic base class; both clauses
// bind their parameter to `Apple?`.
class Apple {
    public int grams;
    public constructor(int grams) { this.grams = grams; }
}
interface Store<T> {
    function put(T x): void;
    function last(): T;
}
class Keeper<E> {
    public E kept;
    public constructor(E first) { this.kept = first; }
    public function put(E x): void { this.kept = x; }
    public function last(): E { return this.kept; }
}
class AppleKeeper extends Keeper<Apple?> implements Store<Apple?> {
    public constructor(Apple first) : super(first) {}
}

Store<Apple?> store = new AppleKeeper(new Apple(3));
Apple? kept = store.last();
if (kept != null) { print(kept.grams); }
store.put(null);
print(store.last() == null);

// Expected output:
// 3
// true
