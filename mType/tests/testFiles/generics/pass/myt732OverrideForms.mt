// MYT-732: overrides of parameters with type arguments. Each call goes through a
// parent-typed variable and must run the subclass's method.
import * from "../../lib/primitives/Int.mt";

class Apple { }
class Bag<T> { }
class Two<A, B> { }

class Tray<T> {
    public function plain(Bag<T> x): string { return "parent"; }
    public function same(Two<T, T> x): string { return "parent"; }
    public function nested(Two<T, Bag<T>> x): string { return "parent"; }
    public function mixed(Two<T, T> x, int n, T y): string { return "parent"; }
    public function array(Bag<T>[] x): string { return "parent"; }
    public function fixed(Two<Apple, T> x): string { return "parent"; }
    public function <U> own(Bag<U> x): string { return "parent"; }
    public function <U> bare(U x, Bag<T> y): string { return "parent"; }
}

class Mid<E> extends Tray<E> { }

class Sub extends Tray<Apple> {
    public function plain(Bag<Apple> x): string { return "plain"; }
    public function same(Two<Apple, Apple> x): string { return "same"; }
    public function nested(Two<Apple, Bag<Apple>> x): string { return "nested"; }
    public function mixed(Two<Apple,Apple> x, int n, Apple y): string { return "mixed " + n; }
    public function array(Bag<Apple>[] x): string { return "array"; }
    public function fixed(Two<Apple, Apple> x): string { return "fixed"; }
    public function <V> own(Bag<V> x): string { return "own"; }
    public function <V> bare(V x, Bag<Apple> y): string { return "bare"; }
}

// Two levels below the declaring class.
class Leaf extends Mid<Apple> {
    public function plain(Bag<Apple> x): string { return "leaf plain"; }
    public function same(Two<Apple, Apple> x): string { return "leaf same"; }
    public function nested(Two<Apple, Bag<Apple>> x): string { return "leaf nested"; }
    public function <W> own(Bag<W> x): string { return "leaf own"; }
}

// A `?` inside type arguments is not part of the comparison.
class Basket { public function hold(Bag<Apple> x): string { return "parent"; } }
class LooseBasket extends Basket { public function hold(Bag<Apple?> x): string { return "hold"; } }

function show(Tray<Apple> t): void {
    Bag<Apple> bag = new Bag<Apple>();
    Two<Apple, Apple> two = new Two<Apple, Apple>();
    print(t.plain(bag));
    print(t.same(two));
    print(t.nested(new Two<Apple, Bag<Apple>>()));
    print(t.mixed(two, 3, new Apple()));
    print(t.array(new Bag<Apple>[1]));
    print(t.fixed(two));
    print(t.own<Int>(new Bag<Int>()));
    print(t.bare<Int>(new Int(1), bag));
}

show(new Sub());
print("--");
show(new Leaf());
print("--");
Basket basket = new LooseBasket();
print(basket.hold(new Bag<Apple>()));
print(new LooseBasket().hold(new Bag<Apple>()));
Sub sub = new Sub();
print(sub.same(new Two<Apple, Apple>()));
print(sub.own<Int>(new Bag<Int>()));
