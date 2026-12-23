// MYT-727: null Stored In A Field Whose Binding Is Not Nullable.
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

Holder<Apple> h = new Holder<Apple>(new Apple());
print("unreachable");
h.value = null;
