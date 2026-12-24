// The result of a call to an overloaded method has the type of the overload that
// runs. It had the type of the one declared last: "cannot assign string to int".
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";

interface Num { function run(int n): int; }
interface Zero { function get(): int; }
class Apple { public string name; public constructor(string name) { this.name = name; } }

class Use {
    // Declared before the class it calls.
    public static function run(int n): int { string s = Pick::f("a"); int i = Pick::f(n); return i; }
}

class Pick {
    public static function f(int x): int { return x + 1; }
    public static function f(string s): string { return s + "!"; }
    public static function find(string name): Apple { return new Apple(name); }
    public static function find(int n): Apple? { return n > 0 ? new Apple("nr " + n) : null; }
    public static function add(string s): int { return 7; }
    public static function add(int n): void { print("added " + n); }
    public static function <T> same(T v): T { return v; }
    public static function <T> same(T v, int n): T[] { return [v]; }

    public static function run(int n): int {
        string s = f("a");
        int i = f(n);
        Apple apple = find("red");
        int added = add("x");
        add(3);
        print(s + " " + i + " " + apple.name + " " + added);
        return Pick::f(i) + f(1);
    }

    public function go(Num f): int { return f.run(1); }
    public function go(Zero f): string { return "zero " + f.get(); }
    public function go(string s): Apple { return new Apple(s); }
    public function mixed(int n): int { return n; }
    public static function mixed(string s): string { return s; }
    public function all(): string {
        int n = go(x -> x + 1);
        string s = this.go(() -> 5);
        return n + ", " + s + ", " + go("a").name;
    }
}
class SubPick extends Pick {
    public constructor() : super() { }
    public static function f(bool b): bool { return !b; }
    public static function each(): string {
        int i = f(1);
        bool b = f(true);
        string s = SubPick::f("s");
        return i + " " + b + " " + s;
    }
}

print(Pick::run(6) + " " + Use::run(6));
print(SubPick::each());
Pick pick = new Pick();
print(pick.all());
int number = pick.go(x -> x * 9);
string text = pick.go(() -> 1);
int one = pick.mixed(1);
string mixed = Pick::mixed("m");
print(number + ", " + text + ", " + pick.go("b").name + ", " + one + ", " + mixed);
Apple? found = Pick::find(0);
print(found == null);
Apple[] apples = Pick::same<Apple>(new Apple("c"), 1);
Apple same = Pick::same<Apple>(apples[0]);
print(same.name + " " + apples.length);
