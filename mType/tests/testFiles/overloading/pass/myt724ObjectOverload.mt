// MYT-724: f(Object) takes every reference: a promise, an array and a value
// typed by an interface matched no overload. A nearer parameter still wins.
import * from "../../lib/primitives/Int.mt";

class Done {
    public int n;
    public constructor(int n) { this.n = n; }
    public function toString(): string { return "Done " + this.n; }
}

class Job {
    public constructor() { }
    public function async make(int n): Promise<Done> { return new Done(n); }
    public function async count(int n): Promise<Int> { return n; }
}

interface Named { function name(): string; }
class Dog implements Named {
    public constructor() { }
    public function name(): string { return "dog"; }
}

class Pick {
    public static function any(Object o): string { return "Object"; }
    public static function any(int n): string { return "int"; }
    public static function any(string s): string { return "string"; }

    public static function near(Object o): string { return "Object"; }
    public static function near(Promise<Done> p): string { return "Promise"; }
    public static function near(Named n): string { return "Named"; }
    public static function near(int[] a): string { return "int[]"; }

    public constructor() { }
    public function pair(Object a, Object b): string { return "Object, Object"; }
    public function pair(Object a, Named b): string { return "Object, Named"; }
}

Job job = new Job();
Promise<Done> p = job.make(1);
int[] numbers = [1, 2];
Named named = new Dog();
Dog dog = new Dog();

print(Pick::any(p) + " " + Pick::any(numbers) + " " + Pick::any(named) + " " + Pick::any(dog) + " " + Pick::any(1) + " " + Pick::any("a"));
print(Pick::near(p) + " " + Pick::near(numbers) + " " + Pick::near(named) + " " + Pick::near(job));
Pick pick = new Pick();
print(pick.pair(p, numbers) + " / " + pick.pair(numbers, named));
