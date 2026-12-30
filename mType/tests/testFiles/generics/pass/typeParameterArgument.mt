// A value of type T fits a parameter of type T, of Object and of the bound of T.
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";

class Pear { public constructor() { } public function name(): string { return "pear"; } }
class Conference extends Pear { public constructor() : super() { } @Override public function name(): string { return "conference"; } }
class Crate<E> {
    public E held;
    public constructor(E held) { this.held = held; }
    public function put(E next): E { E old = this.held; this.held = next; return old; }
}
class Shop {
    public constructor() { }
    public function any(Object o): string { return "any " + o; }
    public function pear(Pear p): string { return p.name(); }
    public function text(String s): string { return "text " + s; }
    public function <T> same(T x): T { return x; }
    public function <T> show(T x): string { return this.any(x) + ", " + this.any(this.same<T>(x)); }
    public function <Item extends Pear> name(Item x): string { return this.pear(x) + " " + this.pear(this.same<Item>(x)); }
    public function <T> swap(Crate<T> crate, T x): T { return crate.put(x); }
    public function <T> narrow(T x): string {
        if (x isClassOf String) { return this.text((String) x); }
        return this.any(x);
    }
}

Shop shop = new Shop();
print(shop.show<Int>(5));
print(shop.name<Conference>(new Conference()));
print(shop.swap<Int>(new Crate<Int>(1), 2));
print(shop.narrow<String>("a") + ", " + shop.narrow<Int>(4));

// Expected output:
// any 5, any 5
// conference conference
// 1
// text a, any 4
