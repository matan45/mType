// MYT-727: a Nullable Result Passed To A Non-Null Parameter.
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

function gramsOf(Apple a): int { return a.grams; }
Holder<Apple?> h = new Holder<Apple?>(null);
print("unreachable");
print(gramsOf(h.get()));
