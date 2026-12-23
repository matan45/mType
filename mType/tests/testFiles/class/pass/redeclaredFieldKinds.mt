// Redeclared fields of other kinds: final, static, float, value class, and the
// fields of a generic parent.
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";

class Fixed {
    public final int id;
    public constructor(int id) { this.id = id; }
    public function base(): int { return this.id; }
}
class Refixed extends Fixed {
    public final int id;
    public constructor(int a, int b): super(a) { this.id = b; }
    public function own(): int { return this.id; }
}
Refixed r = new Refixed(1, 2);
print("final: " + r.base() + " " + r.own() + " " + r.id);

class Counter {
    public static int total = 0;
    public int shared;
    public constructor() { this.shared = 1; Counter::total = Counter::total + 1; }
    public function touch(): void { total = total + 10; this.shared += 10; }
}
class Local extends Counter {
    public int total;
    public static int shared = 500;
    public constructor(): super() { this.total = 5; }
    public function own(): string { return this.total + " " + Local::shared; }
    public function parents(): string { return Counter::total + " " + super.shared; }
}
Local l = new Local();
l.touch();
print("static against instance: " + l.own() + " / " + l.parents());

value class Point {
    public int x;
    public constructor(int x) { this.x = x; }
    public function moved(int by): Point { Point p = new Point(this.x); p.x += by; p.x++; return p; }
}
class Placed {
    public Point at;
    public constructor(int x) { this.at = new Point(x); }
    public function move(int x): void { this.at.x = x; at.x += 1; at.x++; }
    public function where(): int { return this.at.x; }
}
class Replaced extends Placed {
    public Point at;
    public constructor(int a, int b): super(a) { this.at = new Point(b); }
    public function own(): int { return at.x; }
}
Replaced p = new Replaced(1, 2);
p.move(20);
print("value class: " + p.where() + " " + p.own() + " " + new Point(3).moved(4).x);

class Cell<T> {
    public T item;
    public constructor(T item) { this.item = item; }
    public function get(): T { return this.item; }
    public function set(T v): void { this.item = v; }
    public function swap(T v): T { T old = item; item = v; return old; }
}
class Named extends Cell<Int> {
    public string item;
    public constructor(Int a, string b): super(a) { this.item = b; }
    public function own(): string { return this.item; }
}
Named n = new Named(1, "one");
print("generic: " + n.get() + " " + n.own());
n.set(2);
print("generic: " + n.swap(3) + " " + n.get() + " " + n.item);
Cell<Int> cell = n;
cell.item = 4;
print("generic: " + cell.item + " " + n.own());

class Weighed {
    public float w = 1.5;
    public constructor() { }
    public function grow(int by): float { this.w = by; w += 1; return this.w; }
}
class Reweighed extends Weighed {
    public float w = 9.5;
    public constructor(): super() { }
    public function own(): float { return this.w; }
}
Reweighed w = new Reweighed();
print("float: " + w.grow(2) + " " + w.own());
