// MYT-727: a Call Chain Of A Nullable Binding Is Checked.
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

Holder<Holder<Apple?>> h = new Holder<Holder<Apple?>>(new Holder<Apple?>(null));
print("unreachable");
print(h.get().get().grams);
