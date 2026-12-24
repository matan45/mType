// MYT-744: a lambda chooses the overload whose interface has a method with as
// many parameters. It had no type at all: such a call had "no matching
// overload", and a constructor or a generic function ran whichever came first
// or last.
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";

interface Num { function run(int n): int; }
interface Zero { function get(): int; }
interface Loader { function load(int n): Promise<Int>; }
interface Fn<T> { function apply(T v): T; }
interface Sup<T> { function give(): T; }
interface N { function run(int n): int; }
class Pet { public constructor() { } }

function go(Num f): string { return "num " + f.run(1); }
function go(Zero f): Int { return new Int(f.get()); }
function go(string s): string { return "string " + s; }
function any(Object o): string { return "object"; }
function any(Zero f): string { return "zero"; }
function async load(Loader f): Promise<void> { print("load " + await f.load(4)); }
function async load(Zero f): Promise<void> { print("zero"); }
function pair(Num f, Object o): string { return "num first"; }
function pair(Object o, Zero f): string { return "zero second"; }
function <T> wrap(Fn<T> f, T v): string { return "fn " + f.apply(v); }
function <T> wrap(Sup<T> f, T v): string { return "sup " + f.give(); }
function one(N n): string { return "interface"; }
function one(Pet p): string { return "class"; }

class Runner {
    public string text;
    public constructor(Zero f) { this.text = "zero " + f.get(); }
    public constructor(Num f) { this.text = "num " + f.run(2); }
    public constructor(Num f, Pet p) { this.text = "num, pet"; }
    public constructor(Zero f, Object o) { this.text = "zero, object"; }
    public function go(Num f): string { return "num " + f.run(3); }
    public function go(Zero f): Int { return new Int(f.get()); }
    public function <T> wrap(Fn<T> f, T v): string { return "fn " + f.apply(v); }
    public function <T> wrap(Sup<T> f, T v): string { return "sup " + f.give(); }
    public static function of(Num f): string { return "num " + f.run(4); }
    public static function of(Zero f): string { return "zero " + f.get(); }
    public static function <T> wrapped(Fn<T> f, T v): string { return "fn " + f.apply(v); }
    public static function <T> wrapped(Sup<T> f, T v): string { return "sup " + f.give(); }
}
class Fast extends Runner {
    public constructor(int n) : super(x -> x * n) { }
    public constructor() : super(() -> 9) { }
}

string text = go(x -> x + 1);
Int number = go(() -> 5);
print(text + ", " + number + ", " + go("s"));
print(any(x -> x) + " " + any(() -> 5) + " " + any(new Pet()));
load(async n -> new Int(n));
load(() -> 5);
print(pair(x -> x, new Pet()) + ", " + pair(new Pet(), () -> 5));
print(wrap(x -> x, new Int(6)) + ", " + wrap(() -> new Int(7), new Int(6)));
print(wrap<Int>(x -> new Int(x + 1), new Int(6)) + ", " + wrap<Int>(() -> new Int(7), new Int(6)));
print(one(new Pet()) + " " + one(x -> x));

Runner runner = new Runner(x -> x);
print(runner.text + ", " + new Runner(() -> 5).text + ", " + new Runner(x -> x, new Pet()).text + ", "
    + new Runner(() -> 5, new Pet()).text + ", " + new Fast(3).text + ", " + new Fast().text);
print(runner.go(x -> x) + ", " + runner.go(() -> 5) + ", " + Runner::of(x -> x) + ", " + Runner::of(() -> 5));
print(runner.wrap<Int>(x -> x, new Int(1)) + ", " + runner.wrap<Int>(() -> new Int(2), new Int(1)) + ", "
    + Runner::wrapped<Int>(x -> x, new Int(1)) + ", " + Runner::wrapped<Int>(() -> new Int(2), new Int(1)));
