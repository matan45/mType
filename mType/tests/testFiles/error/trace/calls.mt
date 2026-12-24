// MYT-743: every kind of call, run until all of it is compiled and then made
// to fail. The trace has the lines and places the interpreter gives it.
import * from "../../lib/exceptions/Exception.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";

interface Shape { function area(int scale): int; }

function check(int value, string what): int {
    if (value > 5) { throw new Exception(what); }
    return value + 1;
}
function plain(int a): int { int b = check(a, "function"); return b * 2; }
function <T> generic(T item, int a): int { int b = check(a, "generic function"); return b; }

class Square implements Shape {
    private int side;
    public constructor(int side) { this.side = side; }
    public function area(int scale): int {
        int sum = 0;
        for (int i = 0; i < this.side; i++) { sum = sum + scale; }
        return sum + check(scale, "interface method");
    }
}
class Circle implements Shape {
    public constructor() {}
    public function area(int scale): int { return check(scale, "other shape") * 3; }
}
class Box {
    protected int size;
    public constructor(int size) { this.size = check(size, "constructor"); }
    public function grow(int by): int { this.size = this.size + check(by, "method"); return this.size; }
    public static function of(int size): int { return check(size, "static method") + 1; }
    public function <U> typed(U other, int n): int { return check(n, "generic method"); }
}
class Crate extends Box {
    public constructor(int size) : super(size) {}
    public function grow(int by): int { return super.grow(by) + 1; }
}
value class Point {
    public int x;
    public constructor(int x) { this.x = x; }
    public function moved(int by): int { return this.x + check(by, "value class"); }
}

class Calls {
    public static function run(int kind, int n): int {
        if (kind == 0) { return plain(n); }
        if (kind == 1) { return generic(new Int(1), n); }
        if (kind == 2) { return new Box(n).grow(0); }
        if (kind == 3) { return new Crate(n).grow(0); }
        if (kind == 4) { return new Box(1).grow(n); }
        if (kind == 5) { return new Crate(1).grow(n); }
        if (kind == 6) { return Box::of(n); }
        if (kind == 7) { return new Box(1).typed<Int>(new Int(4), n); }
        if (kind == 8) { return new Point(1).moved(n); }
        if (kind == 9) {
            Shape shape = n % 2 == 0 ? new Square(2) : new Circle();
            return shape.area(n);
        }
        return 0;
    }
}

for (int kind = 0; kind < 10; kind++) {
    int sum = 0;
    for (int n = 0; n < 8; n++) {
        try {
            sum = sum + Calls::run(kind, n);
        } catch (Exception e) {
            print(e.getMessage());
            print(e.getStackTrace());
        }
    }
    print(sum);
}
