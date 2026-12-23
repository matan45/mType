// MYT-718: a bare call in an instance method names an inherited method as
// `this.m()` does, and wins over a free function of the same name.
class Num {
    private int n;
    public constructor(int n) { this.n = n; }
    public function value(): int { return n; }
}

function describe(): string { return "free describe"; }
function onlyFree(): string { return "free"; }
function hidden(): string { return "free hidden"; }
function tag(): string { return "free tag"; }

class Base {
    protected int count = 0;
    public constructor() {}
    public function bump(): void { count = count + 1; }
    public function add(int by): int { count = count + by; return count; }
    public function describe(): string { return "base"; }
    public function twice(int x): string { return "int " + (x + x); }
    public function twice(string x): string { return "string " + x + x; }
    public function numbers(): int[] { return [1, 2, 3]; }
    public function maybe(bool some): Num? { if (some) { return new Num(9); } return null; }
    public function <U> same(U x): U { return x; }
    public function half(float x): float { return x / 2.0; }
    private function hidden(): string { return "private"; }
    public static function make(): string { return "static make"; }
}

class Middle extends Base {
    public constructor() : super() {}
    public function describe(): string { return "middle"; }
}

class Leaf extends Middle {
    public int start = add(10);
    public constructor() : super() { bump(); }

    public function calls(): void {
        bump();
        print(add(5));
        print(describe());
        print(onlyFree());
        print(hidden());
        print(make());
    }

    public function typed(): void {
        print(twice(4));
        print(twice("ab"));
        print(half(3));
        print(numbers().length);
        int sum = 0;
        for (int n : numbers()) { sum = sum + n; }
        print(sum);
        print(same<Num>(new Num(6)).value());
        Num? found = maybe(true);
        if (found != null) { print(found.value()); }
        print(maybe(false)?.value() == null);
        print(add(add(1)) + add(0));
    }
}

class Shadow extends Base {
    public constructor() : super() {}
    public function describe(): string { return "shadow"; }
    public function both(): string { return describe() + " " + super.describe(); }
    public static function tag(): string { return "own static tag"; }
    public function tags(): string { return tag(); }
}

Leaf leaf = new Leaf();
print(leaf.start);
leaf.calls();
leaf.typed();
print(new Shadow().both());
print(new Shadow().tags());
