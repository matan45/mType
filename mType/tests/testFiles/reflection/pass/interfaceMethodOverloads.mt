import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";
import * from "../../lib/reflect/Class.mt";
import * from "../../lib/reflect/Method.mt";

// MYT-750: the Method of an interface or an abstract class runs the method
// with its parameter types, whatever overload the object's class has first.
class Apple { public int weight = 7; }
class Box<T> { }

interface Sink {
    function put(Apple x): string;
    function box(Box<Apple> x): string;
    function array(Apple[] x): string;
    function ints(int[] x): string;
    function text(string x): string;
    function boxed(Int x): string;
    function real(float x): string;
}

class Drain implements Sink {
    public constructor() { }
    public function put(string x): string { return "string"; }
    public function put(Apple x): string { return "Apple"; }
    public function box(string x): string { return "string"; }
    public function box(Box<Apple> x): string { return "Box<Apple>"; }
    public function array(string x): string { return "string"; }
    public function array(Apple[] x): string { return "Apple[]"; }
    public function ints(string x): string { return "string"; }
    public function ints(int[] x): string { return "int[]"; }
    public function text(int x): string { return "int"; }
    public function text(string x): string { return "string"; }
    public function boxed(string x): string { return "string"; }
    public function boxed(Int x): string { return "Int"; }
    public function real(string x): string { return "string"; }
    public function real(float x): string { return "float"; }
}

function call(string name, Object argument): void {
    Method method = Class::forName("Sink").getMethod(name, 1);
    print(name + ": " + method.invoke(new Drain(), [argument]));
}
call("put", new Apple());
call("box", new Box<Apple>());
call("array", [new Apple()]);
call("ints", [1]);
call("text", new String("a"));
call("boxed", new Int(1));
call("real", new Int(1));

// The class overrides only the other overload.
class DrainKid extends Drain {
    public constructor() : super() { }
    @Override public function put(string x): string { return "kid's string"; }
}
print(Class::forName("Sink").getMethod("put", 1).invoke(new DrainKid(), [new Apple()]));

abstract class Weigher {
    public constructor() { }
    public abstract function weigh(Apple x): int;
}
class Scale extends Weigher {
    public constructor() : super() { }
    public function weigh(int x): int { return x * 1000; }
    @Override public function weigh(Apple x): int { return x.weight; }
}
Method weigh = Class::forName("Weigher").getMethod("weigh", 1);
int total = 0;
for (int i = 0; i < 300; i++) {
    total += (Int) weigh.invoke(new Scale(), [new Apple()]);
}
print(total);

// Inherited by the interface.
interface Two { function put(Apple x, int n): string; function count(int n): string; }
interface Three extends Two { function last(Apple x): string; }
class All implements Three {
    public constructor() { }
    public function put(string x, int n): string { return "string"; }
    public function put(Apple x, int n): string { return "Apple"; }
    public function count(string n): string { return "string"; }
    public function count(int n): string { return "int"; }
    public function last(int x): string { return "int"; }
    public function last(Apple x): string { return "Apple"; }
}
Class three = Class::forName("Three");
print(three.getMethod("put", 2).invoke(new All(), [new Apple(), new Int(1)]));
print(three.getMethod("count", 1).invoke(new All(), [new Int(1)]));
print(three.getMethod("last", 1).invoke(new All(), [new Apple()]));
