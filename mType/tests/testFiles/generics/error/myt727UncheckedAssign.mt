// MYT-727: a Nullable Result Assigned To A Non-Null Variable.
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

Holder<Apple?> h = new Holder<Apple?>(null);
print("unreachable");
Apple a = h.get();
print(a == null);
