// MYT-750: calls compiled in a library, run on classes that it does not know.
class Apple { public constructor() { } }
class Pear extends Apple { public constructor() : super() { } }
class Bag<T> { public constructor() { } public function put(T x): string { return "bag"; } }
interface Named { function f(string x): string; }
class Keeper {
    public constructor() { }
    private function f(int x): string { return "Keeper.f"; }
    public function go(): string { return this.f(1); }
}
class Calls {
    public static function put(Bag<Apple> bag): string { return bag.put(new Pear()); }
    public static function named(Named n): string { return n.f("a"); }
    public static function count(Bag<Apple> bag, Named n, int times): int {
        int right = 0;
        for (int i = 0; i < times; i++) { if (bag.put(new Pear()) == "A" && n.f("a") == "string") { right++; } }
        return right;
    }
}
// The second version of the library declares these another way.
class Box<T> {
    public constructor() { }
    public function put(T x): string { return "an item"; }
    public function put(int x): string { return "an int"; }
    public function <U> tag(U x): string { return "a tag"; }
    public function gone(Apple x): string { return "gone"; }
}
