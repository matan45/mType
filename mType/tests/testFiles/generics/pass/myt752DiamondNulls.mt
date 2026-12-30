// MYT-752: a null among the arguments of `new K<>(...)`. Where only a T that
// takes null lets all of them fit, T takes null: new Box<>(new A()) beside
// new Box<>(null) is a Box<A?>.
import * from "../../lib/primitives/String.mt";

class A { public constructor() { } public function name(): string { return "a"; } }
class Box<T> { public T v; public constructor(T v) { this.v = v; } }
class Same<T> { public T a; public T b; public constructor(T a, T b) { this.a = a; this.b = b; } }
class Two<T> { public Box<T> a; public Box<T> b; public constructor(Box<T> a, Box<T> b) { this.a = a; this.b = b; } }
class With<T> { public Box<T> k; public T v; public constructor(Box<T> k, T v) { this.k = k; this.v = v; } }
class Row<T> { public T[] all; public constructor(T[] all) { this.all = all; } }
class Pair<X, Y> { public X a; public Y b; public constructor(X a, Y b) { this.a = a; this.b = b; } }

function none(): A? { return null; }
function <T> second(T a, T b): T { return b; }
function <T> with(Box<T> k, T v): With<T> { return new With<T>(k, v); }
function <T> row(T[] all): Row<T> { return new Row<T>(all); }
function isBox(Object? o): bool { return o isClassOf Box<A?>; }
function take(Two<A?> two): bool { return two.b.v == null; }

A a = new A();
Box<A> box = new Box<A>(a);
bool yes = true;

// Without a target: a conditional, a call, a literal.
print(isBox(yes ? new Box<>(a) : new Box<>(null)) + " " + isBox(yes ? new Box<>(none()) : new Box<>(a)));
print(isBox(yes ? box : new Box<>(null)) + " " + (yes ? new Box<>(a) : new Box<>(none())).v?.name());
print((second(new Box<>(a), new Box<>(null)).v == null) + " " + isBox(second(new Box<>(none()), box)));
print(second(new Box<>(new Box<>(a)), new Box<>(new Box<>(null))).v.v == null);
print([new Box<>(a), new Box<>(null)].length);

// The arguments of a diamond.
print((new Same<>(new Box<>(a), new Box<>(null)) isClassOf Same<Box<A?>>) + " " + (new Same<>(a, none()) isClassOf Same<A?>));
print((new Two<>(new Box<>(null), new Box<>(a)) isClassOf Two<A?>) + " " + (new Two<>(box, new Box<>(null)) isClassOf Two<A?>));
print((new With<>(new Box<>(a), null) isClassOf With<A?>) + " " + (new With<>(box, none()) isClassOf With<A?>));
print(new Row<>([new Box<>(a), new Box<>(none())]).all.length + " " + (new Row<>([[a], [null]]) isClassOf Row<A?[]>));
print(new Same<>(new Box<>(null), new Box<>(null)).b.v == null);

// With a target.
Box<A?> either = yes ? new Box<>(a) : new Box<>(null);
Two<A?> two = new Two<>(new Box<>(a), new Box<>(null));
Two<A?> ofBox = new Two<>(box, new Box<>(null));
With<A?> own = new With<>(box, null);
With<A?> called = with(box, null);
Row<Box<A?>> boxes = new Row<>([new Box<>(null), box]);
Row<Box<A?>> made = row([new Box<>(null), box]);
print(isBox(either) + " " + (two isClassOf Two<A?>) + " " + (ofBox isClassOf Two<A?>) + " " + (own isClassOf With<A?>));
print((called isClassOf With<A?>) + " " + (boxes isClassOf Row<Box<A?>>) + " " + (made isClassOf Row<Box<A?>>));
print(take(new Two<>(new Box<>(a), new Box<>(null))) + " " + take(new Two<>(box, new Box<>(none()))));

// A narrowed variable is no null, and the others keep what they say.
A? maybe = a;
print((maybe != null ? new Box<>(maybe) : new Box<>(a)).v.name());
print((yes ? new Pair<>(a, "s") : new Pair<>(null, "t")).b.length());
