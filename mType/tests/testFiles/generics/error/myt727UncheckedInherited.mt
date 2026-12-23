// MYT-727: an Inherited Member Of A Nullable Binding Is Checked.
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

class Tray extends Holder<Apple?> { public constructor() : super(null) { } }
class Small extends Tray { public constructor() : super() { } }
Small s = new Small();
print("unreachable");
print(s.get().grams);
