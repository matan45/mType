// `super.m()` has the type of the parent's method, as `this.m()` has: also of
// one further up, of a generic parent and of the overload that is called.
import { Int } from "../../lib/primitives/Int.mt";
import { String } from "../../lib/primitives/String.mt";

class Num {
    public int v;
    public constructor(int v) { this.v = v; }
}

class Base {
    public constructor() {}
    public function count(): int { return 3; }
    public function ratio(): float { return 1.5; }
    public function name(): string { return "base"; }
    public function ready(): bool { return true; }
    public function boxed(): Int { return new Int(4); }
    public function num(): Num { return new Num(5); }
    public function nums(): Num[] { return [new Num(6), new Num(7)]; }
    public function maybe(): Num? { return null; }
    public function pick(int x): string { return "int"; }
    public function pick(string s): int { return 8; }
    public function nothing(): void { print("nothing"); }
}

class Middle extends Base {
    public constructor() : super() { }
}

class Child extends Middle {
    public constructor() : super() { }
    @Override
    public function count(): int { return super.count() * 2; }
    @Override
    public function name(): string { return super.name() + "!"; }

    public function run(): void {
        int a = super.count() + this.count();
        print(a);
        float f = super.count() / 2.0 + super.ratio();
        print(f);
        print(super.name().length());
        if (super.ready() && !(super.count() > 3)) { print("ready"); }
        int unboxed = super.boxed();
        print(unboxed + super.boxed());
        print(super.boxed() == 4);
        print(super.num().v);
        for (Num n : super.nums()) { print(n.v); }
        print(super.nums().length);
        string s = super.pick(1);
        int i = super.pick("x");
        print(s + i);
        inferred = super.ratio();
        print(inferred > 1);
        float widened = super.count();
        print(widened / 2);
        print($"{super.maybe()} {super.count()}{super.count()}");
        super.nothing();
        print(super.maybe() == null);
    }
}
new Child().run();

class Holder<T> {
    protected T value;
    public constructor(T value) { this.value = value; }
    public function get(): T { return this.value; }
    public function all(): T[] { return [this.value, this.value]; }
    public function or(T other): T { return other; }
}

class NumHolder extends Holder<Num> {
    public constructor(Num n) : super(n) { }
    @Override
    public function get(): Num {
        Num n = super.get();
        return new Num(n.v + super.get().v);
    }
    public function sum(): int {
        int total = 0;
        for (Num n : super.all()) { total += n.v; }
        return total + super.or(new Num(100)).v;
    }
}
NumHolder h = new NumHolder(new Num(10));
print(h.get().v);
print(h.sum());

class Pass<E> extends Holder<E> {
    public constructor(E e) : super(e) { }
    public function again(): E { E e = super.get(); return e; }
}
print(new Pass<Num>(new Num(11)).again().v);

class Plain {
    public constructor() {}
    public function text(): int { return super.toString().length() - super.toString().length(); }
}
print(new Plain().text());

// In a loop.
class Counter extends Base {
    public constructor() : super() { }
    public function total(): int {
        int sum = 0;
        for (int i = 0; i < 3000; i++) { sum += super.count() + super.boxed(); }
        return sum;
    }
}
print(new Counter().total());
