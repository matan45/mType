import { String } from "../../lib/primitives/String.mt";

// A store to a field of a value object keeps what its value changed in that
// object: the value is evaluated first, as in Java and C#.
value class V {
    public int x;
    public int y;
    public constructor(int x, int y) { this.x = x; this.y = y; }
    public function move(int by): int { this.y = this.y + by; return by; }
}
value class Line {
    public V start;
    public V end;
    public constructor(V start, V end) { this.start = start; this.end = end; }
}
function show(V v): void { print(v.x + " " + v.y); }

// Local variables.
function locals(): void {
    V v = new V(1, 1);
    v.x = (v.y = 3);
    show(v);
    v.x += (v.y = 5);
    show(v);
    v.x += (v.y += 2);
    show(v);
    v.x = v.y++ + ++v.y;
    show(v);
    v.x = v.move(10);
    show(v);
    v.x += v.move(1) + v.y;
    show(v);
    v.x = (v = new V(7, 8)).y;
    show(v);
    int read = v.x = (v.y = 4) + 1;
    print(read);
    show(v);
}
locals();

// Variables of the top level and of an object, changed by a function.
V g = new V(1, 1);
function changeG(): int { g.y = 50; return 1; }
g.x += changeG();
show(g);
g.x = changeG() + (g.y = 9);
show(g);

class Owner {
    public V v = new V(1, 1);
    public static V shared = new V(1, 1);
    public constructor() {}
    public function change(): int { this.v.y = 50; return 1; }
    public static function changeShared(): int { Owner::shared.y = 60; return 2; }
    public function run(): void {
        this.v.x += this.change();
        show(this.v);
        v.x = (v.y = 6);
        show(v);
        Owner::shared.x += Owner::changeShared();
        show(Owner::shared);
    }
}
new Owner().run();

// Through an object that an expression with an effect gives: it comes first and once.
int calls = 0;
Owner kept = new Owner();
function next(): Owner { calls++; print("next"); return kept; }
function five(): int { print("five"); kept.v.y = 70; return 5; }
next().v.x = five();
show(kept.v);
next().v.x += five();
show(kept.v);
print(calls);

// Fields of fields.
Line line = new Line(new V(1, 2), new V(3, 4));
line.start.x = (line.start.y = 11);
show(line.start);
line.start.x += (line.end.x = 12);
show(line.start);
show(line.end);
line.end = new V(line.end.y = 13, line.start.x = 14);
show(line.start);
show(line.end);

// Elements of an array.
V[] all = [new V(1, 1), new V(2, 2)];
function changeFirst(): int { all[0].y = 50; return 1; }
all[0].x = (all[0].y = 3);
show(all[0]);
all[0].x += (all[0].y = 4);
show(all[0]);
all[0].x += changeFirst();
show(all[0]);
all[1].x = all[1].move(3) + (all[1].y += 2);
show(all[1]);

// In a loop.
function loop(int n): V {
    V v = new V(0, 0);
    for (int i = 0; i < n; i++) {
        v.x += (v.y += 1);
    }
    return v;
}
show(loop(3000));

// The value of a lambda and of an object's toString().
interface Source { function get(): int; }
class Text {
    public constructor() {}
    @Override
    public function toString(): string { g.y = 77; return "t"; }
}
Source source = () -> g.y = 21;
g.x = source.get();
show(g);
g.x = ("" + new Text()).length();
show(g);

// In a constructor.
class Maker {
    public V v = new V(1, 1);
    public constructor(int n) {
        this.v.x = (this.v.y = 4);
        v.x += (v.y = 6);
        for (int i = 0; i < n; i++) { this.v.x += (this.v.y += 1); }
    }
}
show(new Maker(3).v);
int total = 0;
for (int i = 0; i < 3000; i++) { total += new Maker(2).v.x; }
print(total);
