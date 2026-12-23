// A write through a variable whose type is a type parameter bound to a value
// class (`T extends Point`) changes the variable, as it does for a variable of
// the class itself. The changed copy was dropped.

import * from "../../lib/primitives/Int.mt";
import * from "../../lib/collections/ArrayList.mt";

value class Point {
    public int n;
    public float f;
    public constructor(int n) { this.n = n; this.f = 0.5; }
    public function bump(): void { this.n = this.n + 1; }
    public function next(): int { this.n = this.n + 1; return this.n; }
}
value class Line {
    public Point start;
    public constructor(Point start) { this.start = start; }
}

interface Step { function run(): int; }

class Work<T extends Point> {
    public T held;
    public static int calls = 0;
    public constructor(T held) { this.held = held; }

    public function parameter(T p): string { p.n = 9; p.f = 2; return p.n + " " + p.f; }
    public function value(T p): int { return (p.n = 4) + p.n; }
    public function compound(T p): string { p.n += 10; p.n++; ++p.n; int old = p.n--; return old + " " + p.n; }
    public function local(T p): int { T copy = p; copy.n = 7; return copy.n * 100 + p.n; }
    public function field(): string {
        this.held.n = 5;
        held.n = held.n + 1;
        this.held.bump();
        return this.held.n + " " + held.next();
    }
    public function called(T p): string { p.bump(); int r = p.next(); return p.n + " " + r; }
    public function element(T[] ps): string { ps[0].n = 3; ps[0].bump(); ps[1].n += 5; return ps[0].n + " " + ps[1].n; }
    public function loop(T p): int { for (int i = 0; i < 3000; i++) { p.n = p.n + 1; p.bump(); } return p.n; }
    public function lambda(T p): string {
        Step step = () -> { p.n = p.n + 10; p.bump(); return p.n; };
        int first = step.run();
        return first + " " + step.run() + " " + p.n;
    }
    public function inLambda(T p): int {
        Step step = () -> { T copy = p; for (int i = 0; i < 3000; i++) { copy.n += 1; copy.bump(); } return copy.n; };
        return step.run();
    }
    public function nullable(T? p): int { if (p == null) { return 0; } p.n = 6; p.bump(); return p.n; }
    public function <U extends Point> second(U u): int { u.n = 8; return u.n; }
}

class Shape { public Point center; public Point[] corners; public constructor(Point p) { this.center = p; this.corners = [p, p]; } }
class Shapes<S extends Shape> {
    public constructor() {}
    // The fields of a reference class reached through its type parameter.
    public function move(S s): string {
        s.center.n = 20;
        s.center.bump();
        s.corners[1].n = 30;
        s.corners[1].bump();
        return s.center.n + " " + s.corners[0].n + " " + s.corners[1].n;
    }
}

class Lines<L extends Line> {
    public constructor() {}
    public function deep(L line): int { line.start.n = 6; line.start.bump(); return line.start.n; }
}

function <T extends Point> free(T p): T { p.n = p.n + 1; p.bump(); return p; }

Work<Point> w = new Work<Point>(new Point(1));
Point mine = new Point(1);
print("parameter: " + w.parameter(mine) + " " + mine.n);
print("value: " + w.value(mine));
print("compound: " + w.compound(mine));
print("local: " + w.local(mine));
print("field: " + w.field() + " " + w.held.n);
print("called: " + w.called(mine));
print("element: " + w.element([new Point(1), new Point(2)]));
print("loop: " + w.loop(mine));
print("lambda: " + w.lambda(mine) + " " + w.inLambda(mine));
print("nullable: " + w.nullable(mine) + " " + w.nullable(null));
print("second: " + w.second<Point>(mine));
print("deep: " + new Lines<Line>().deep(new Line(mine)));
Shape shape = new Shape(mine);
print("shape: " + new Shapes<Shape>().move(shape) + " " + shape.center.n);
print("free: " + free<Point>(mine).n + " " + mine.n);

// A reference class: the object itself changes, as before.
class Ref { public int n; public float f; public constructor() { this.n = 0; this.f = 0.0; } }
class RefWork<T extends Ref> { public constructor() {} public function set(T r): void { r.n = 3; r.f = 4; } }
Ref r = new Ref();
new RefWork<Ref>().set(r);
print("reference: " + r.n + " " + r.f);
