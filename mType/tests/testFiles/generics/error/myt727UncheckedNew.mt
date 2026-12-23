// MYT-727: a Result Of A New Object With A Nullable Binding Is Checked.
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

print("unreachable");
print(new Holder<Apple?>(null).get().grams);
