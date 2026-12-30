import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";

// MYT-750: a static call runs the overload the compiler chose. The run-time
// types of the arguments have no say in it.
class Apple { public int weight = 7; public constructor() { } }
class Pear { public constructor() { } }

class Choice {
    public static function of(Object x): string { return "Object"; }
    public static function of(Apple x): string { return "Apple " + x.weight; }
    public static function number(Object x): string { return "Object"; }
    public static function number(Int x): string { return "Int"; }
    private static function hidden(int n): string { return "int"; }
    public static function hidden(string s): string { return "string"; }
    public static function wide(float n): string { return "float"; }
    private static function wide(int n): string { return "int"; }
    public static function own(): string { return wide(1) + " " + Choice::hidden(1); }
}

Object apple = new Apple();
Object[] fruits = [apple, new Pear(), new Apple()];
string all = "";
for (Object fruit : fruits) { all += Choice::of(fruit) + " "; }
print(all + Choice::of(new Apple()));

int objects = 0;
for (int i = 0; i < 400; i++) {
    if (Choice::of(fruits[i % 3]) == "Object") { objects++; }
}
print(objects);

Object number = new Int(1);
print(Choice::number(number) + " " + Choice::number(new Int(1)));

// A private overload does not count outside of the class.
print(Choice::hidden("a"));
print(Choice::wide(1));
print(Choice::own());
class Elsewhere { public static function call(): string { return Choice::wide(1); } }
print(Elsewhere::call());

class Shop {
    public constructor() { }
    public function sell(float price): string { return "float"; }
    private function sell(int price): string { return "int"; }
}
print(new Shop().sell(1));

// The initial value of a static field calls the class's methods, its own and
// inherited ones, by their names alone.
class Base {
    public constructor() { }
    public static function twice(int n): int { return n * 2; }
    public static function twice(string s): string { return s + s; }
}
class Start extends Base {
    public constructor() : super() { }
    public static int number = next(1);
    public static string text = next("a");
    public static int inherited = twice(21);
    public static string inheritedText = twice("ab");
    private static function next(int n): int { return n + 1; }
    private static function next(string s): string { return s + "b"; }
}
print(Start::number + " " + Start::text + " " + Start::inherited + " " + Start::inheritedText);
