// MYT-727: a Nullable Result Returned As Non-Null.
class Apple {
    public int grams = 4;
    public constructor() { }
}
class Holder<T> {
    public T value;
    public constructor(T value) { this.value = value; }
    public function get(): T { return this.value; }
    public function set(T value): void { this.value = value; }
}

function first(Holder<Apple?> h): Apple { return h.get(); }
print("unreachable");
print(first(new Holder<Apple?>(null)) == null);
