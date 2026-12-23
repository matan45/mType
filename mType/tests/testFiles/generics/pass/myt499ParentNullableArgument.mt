// MYT-499: `extends Holder<Apple?>`: an override may write the `?` or leave it
// out, and inherited members (a `T[]` parameter too) keep working.
class Apple {
    public int grams;
    public constructor(int grams) { this.grams = grams; }
}
class Holder<T> {
    public T value;
    public constructor(T value) { this.value = value; }
    public function describe(T x): string { return "holder"; }
    public function count(T[] xs): int { return xs.length; }
}
class WithMark extends Holder<Apple?> {
    public constructor(Apple a) : super(a) {}
    public function describe(Apple? x): string { return x == null ? "none" : "apple"; }
}
class WithoutMark extends Holder<Apple?> {
    public constructor(Apple a) : super(a) {}
    public function describe(Apple x): string { return "apple " + x.grams; }
}

WithMark a = new WithMark(new Apple(1));
print(a.describe(null));
print(a.count(new Apple[2]));
Apple? own = a.value;
if (own != null) { print(own.grams); }
Holder<Apple> b = new WithoutMark(new Apple(2));
print(b.describe(new Apple(3)));
print(b isClassOf Holder<Apple>);

// Expected output:
// none
// 2
// 1
// apple 3
// true
