// MYT-727: nullable bindings in a hot function, in both tiers.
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

function walk(Holder<Apple?> h, int turns): int {
    int total = 0;
    Apple apple = new Apple();
    for (int i = 0; i < turns; i++) {
        if (i % 2 == 0) { h.set(null); } else { h.set(apple); }
        Apple? now = h.get();
        if (now != null) { total = total + now.grams; }
        Apple? direct = h.value;
        if (direct == null) { total = total + 1; }
    }
    return total;
}
print(walk(new Holder<Apple?>(null), 20000));
