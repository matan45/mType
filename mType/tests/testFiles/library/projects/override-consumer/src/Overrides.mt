// MYT-750: a library's call runs the override of the method it was compiled
// for, and no other method that a class of the program has beside it.
import lib "OverrideLib";

class Leaf<T> extends Bag<Apple> {
    public constructor() : super() { }
    @Override public function put(Apple x): string { return "A"; }
    public function put(T x): string { return "leaf"; }
}
class N implements Named {
    public constructor() { }
    @Override public function f(string x): string { return "string"; }
    public function f(int x): string { return "int"; }
}
class M extends N {
    public constructor() : super() { }
    @Override public function f(int x): string { return "M int"; }
}
class Open extends Keeper {
    public constructor() : super() { }
    public function f(int x): string { return "Open.f"; }
}

@EntryPoint
class App {
    public static function boxed(): string {
        Box<Apple> box = new Box<Apple>();
        return box.put(new Pear()) + ", " + box.put(1) + ", " + box.tag<Apple>(new Apple());
    }
    public static function gone(): string { return new Box<Apple>().gone(new Apple()); }
    public static function main(string[] args): void {
        Leaf<Pear> leaf = new Leaf<Pear>();
        print(leaf.put(new Pear()) + ", " + Calls::put(leaf));
        print(Calls::named(new N()) + ", " + Calls::named(new M()));
        print(new Open().go() + ", " + new Open().f(1));
        print(Calls::count(leaf, new M(), 3000));
        print(App::boxed());
    }
}
