// A generic class may have a one-letter name. The parser took every such name
// for a type parameter, so `H<Int> h` did not parse outside `new`.
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/collections/ArrayList.mt";

interface I<T> { function get(): T; }

class H<T> implements I<T> {
    public T item;
    public H<T>? next = null;
    public constructor(T item) { this.item = item; }
    public function get(): T { return this.item; }
    public function join(H<T> other): H<T> { this.next = other; return other; }
    public static function <A> of(A item): H<A> { return new H<A>(item); }
}
class P<A, B> {
    public A a;
    public B b;
    public constructor(A a, B b) { this.a = a; this.b = b; }
}
class K<T> extends H<H<T>> { public constructor(H<T> h) : super(h) { } }

class User {
    private H<Int> mine = new H<Int>(9);
    public final P<Int, H<Int>> pair = new P<Int, H<Int>>(1, new H<Int>(2));
    public function sum(): int { return this.mine.item.getValue() + this.pair.b.item.getValue(); }
}

function wrap(H<Int> h, H<Int>[] all): H<H<Int>> {
    H<Int>? none = null;
    final H<Int> kept = h;
    for (H<Int> each : all) { print("each " + each.item); }
    Object o = kept;
    H<Int> back = (H<Int>) o;
    print((o isClassOf H<Int>) + " " + (none == null));
    return new H<H<Int>>(back);
}

// Comparisons of one-letter variables stay comparisons.
function compare(int A, int B): string {
    bool less = A < B;
    if (A < B) { return "less " + less + " " + (B > A); }
    return "not less " + ((A < B) || A > (B));
}

H<Int> top = new H<Int>(1);
print(wrap(top, [top, new H<Int>(5)]).item.item);
print(top.join(new H<Int>(3)).get());
print(H::of<Int>(7).get());
print(new K<Int>(top).get().get());
print(new User().sum());
I<Int> seen = new H<Int>(8);
print(seen.get());
ArrayList<H<Int>> list = new ArrayList<H<Int>>();
list.add(top);
for (H<Int> each : list) { print("listed " + each.get()); }
H<Int>[] some = new H<Int>[2];
print(some.length);
print(compare(1, 2));
print(compare(2, 1));
int T = 3;
int N = 4;
print(T < N);
print((T < N) == (N > T));
