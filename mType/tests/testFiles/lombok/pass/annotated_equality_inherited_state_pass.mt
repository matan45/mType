// @Data / @EqualsAndHashCode on generic and abstract classes and on classes
// whose ancestors have fields: the equality covers the inherited state, holds
// in both directions, takes null, and ignores type arguments as Object's
// default does.
import * from "../../lib/collections/ArrayList.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";

@EqualsAndHashCode
class Slot<T> { public int n; public constructor(int n) { this.n = n; } }
@EqualsAndHashCode
class Holder<T> { public T? item; public constructor(T? item) { this.item = item; } }
class Plain<T> { public int n; public constructor(int n) { this.n = n; } }

// The parent has fields and no equality of its own that covers them.
class Tagged { public string tag; public constructor(string tag) { this.tag = tag; } }
@EqualsAndHashCode
class Counted extends Tagged { public int n; public constructor(string tag, int n): super(tag) { this.n = n; } }

// The parent's pair is generated; the child has a field it cannot compare one by one.
// It gets Object's default, which takes two lists as equal only when they are one.
class Point { public int x; public constructor(int x) { this.x = x; } }
@EqualsAndHashCode
class Path extends Point { public ArrayList<Int> steps; public constructor(int x, ArrayList<Int> steps): super(x) { this.steps = steps; } }

// An abstract class that asks, over a base with methods only and one with fields.
abstract class Shape { public constructor() { } public function sides(): int { return 0; } }
@EqualsAndHashCode
abstract class Solid extends Shape { public int volume; public constructor(int volume): super() { this.volume = volume; } }
@EqualsAndHashCode
class Cube extends Solid { public string name; public constructor(int volume, string name): super(volume) { this.name = name; } }
class Ball extends Solid { public constructor(int volume): super(volume) { } }

function pair(string label, Object x, Object y): void {
    print(label + " " + x.equals(y) + " " + y.equals(x) + " " + (x.hashCode() == y.hashCode()));
}
function steps(int n): ArrayList<Int> { ArrayList<Int> l = new ArrayList<Int>(); l.add(new Int(n)); return l; }

pair("Slot same", new Slot<Int>(1), new Slot<Int>(1));
pair("Slot differs", new Slot<Int>(1), new Slot<Int>(2));
pair("Slot type arguments", new Slot<Int>(1), new Slot<String>(1));
pair("Plain type arguments", new Plain<Int>(1), new Plain<String>(1));
pair("Holder same", new Holder<Int>(new Int(1)), new Holder<Int>(new Int(1)));
pair("Holder nulls", new Holder<Int>(null), new Holder<Int>(null));
pair("Holder null and value", new Holder<Int>(null), new Holder<Int>(new Int(1)));
pair("Holder type arguments", new Holder<Int>(null), new Holder<String>(null));
pair("Counted same", new Counted("a", 1), new Counted("a", 1));
pair("Counted inherited differs", new Counted("a", 1), new Counted("b", 1));
ArrayList<Int> shared = steps(1);
pair("Path same", new Path(1, shared), new Path(1, shared));
pair("Path inherited differs", new Path(1, shared), new Path(2, shared));
pair("Path own differs", new Path(1, shared), new Path(1, steps(2)));
pair("Cube same", new Cube(8, "c"), new Cube(8, "c"));
pair("Cube inherited differs", new Cube(8, "c"), new Cube(9, "c"));
pair("Ball same", new Ball(8), new Ball(8));
pair("Cube Ball", new Cube(8, "c"), new Ball(8));

Object? nothing = null;
print(new Cube(8, "c").equals(nothing));
print(new Slot<Int>(1).equals(nothing));
print(new Counted("a", 1).equals(nothing));
