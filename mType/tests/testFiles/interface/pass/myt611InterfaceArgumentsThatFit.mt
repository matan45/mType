// MYT-611: the argument check of a call through an interface accepts what a
// class method accepts: a boxable primitive for its box, a lambda for a
// functional interface, an array, an object or null for Object?, an int for
// a float, an argument typed by a type parameter, and a method inherited
// from an extended interface.
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/Float.mt";
import * from "../../lib/primitives/Bool.mt";
import * from "../../lib/primitives/String.mt";
class Num { public int n; public constructor(int n) { this.n = n; } }
class Tag { public constructor() {} }

interface Reader { function read(): int; }
interface Fn<A, B> { function apply(A a): B; }
interface Runner { function run(Reader r): int; }
interface Sink { function take(Object? o): void; }
interface Consumer<T> { function accept(T v): void; }
interface Scale { function apply(float f): float; }
interface Base<T> { function put(T v): int; }
interface Mid<E> extends Base<E> { function size(): int; }

class Inc implements Fn<Int, Int> {
    public constructor() {}
    public function apply(Int a): Int { return new Int(a.getValue() + 1); }
}

class Direct implements Runner {
    public constructor() {}
    public function run(Reader r): int { return r.read() + 1; }
}

class Printer implements Sink {
    public constructor() {}
    public function take(Object? o): void { print("took"); }
}

class NumPrinter implements Consumer<Num> {
    public constructor() {}
    public function accept(Num v): void { print(v.n); }
}

class Twice implements Scale {
    public constructor() {}
    public function apply(float f): float { return f * 2.0; }
}

class Store implements Mid<Num> {
    public constructor() {}
    public function put(Num v): int { return v.n; }
    public function size(): int { return 1; }
}

function <T> feed(Consumer<T> c, T v): void { c.accept(v); }

Fn<Int, Int> f = new Inc();
print(f.apply(5).getValue());

Runner runner = new Direct();
print(runner.run(() -> 5));

Sink s = new Printer();
int[] a = [1];
s.take(a);
s.take(null);
s.take(new Tag());

feed<Num>(new NumPrinter(), new Num(3));

Scale scale = new Twice();
print(scale.apply(1.5));
print(scale.apply(3));

Mid<Num> m = new Store();
print(m.put(new Num(7)));

// Expected output:
// 6
// 6
// took
// took
// took
// 3
// 3
// 6
// 7
