// The T a function returns is the call's type argument: it unboxes, chooses an
// overload and has the members of its class.
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";

class Apple { public string name; public constructor(string name) { this.name = name; } }
class Golden extends Apple { public constructor() : super("golden") { } }
class Box<T> { public T item; public constructor(T item) { this.item = item; } }
function <T> same(T value): T { return value; }
function <T> maybe(T value, bool give): T? { return give ? value : null; }
function <T> twice(T value): T { return same<T>(same(value)); }
function <T> boxed(T value): Box<T> { return same<Box<T>>(new Box<T>(value)); }
function show(Apple apple): string { return "apple " + apple.name; }
function show(Int number): string { return "number " + number; }

int five = same<Int>(new Int(5));
int six = same(new Int(6));
Apple apple = same<Golden>(new Golden());
Apple[] apples = same<Apple[]>([apple]);
print(five + six + same<Int>(new Int(1)));
print(same<Golden>(new Golden()).name + ", " + same<Int[]>([new Int(3)])[0]);
print(show(same<Golden>(new Golden())) + ", " + show(same<Int>(new Int(7))) + ", " + show(twice<Int>(new Int(8))));
print(boxed<Apple>(apple).item.name + " " + apples.length);
Apple? none = maybe<Apple>(apple, false);
print(none == null);
print(same<String>(new String("a")) + same<String>(new String("b")));
