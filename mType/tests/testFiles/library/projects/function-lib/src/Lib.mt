// MYT-744: functions a program calls in a library.
class Apple { public int grams; public constructor(int grams) { this.grams = grams; } }
class Part { public float size; public constructor(float size) { this.size = size; } }
class Golden extends Apple { public constructor() : super(100) { } }
class Crate<T> { public T? item; public constructor(T? item) { this.item = item; } }
interface Grower { function grow(int grams): Apple; }
interface Shower<T> { function show(T value): string; }

class Tools {
    public constructor() { }
    public static function half(float f): float { return f / 2; }
    public static function <T> holds(Object o): bool { return o isClassOf Crate<T>; }
    public static function <T> kind(Crate<T> c): string { return (c isClassOf Crate<T>) ? "crate" : "no crate"; }
    public function <T> keeps(Object o): bool { return o isClassOf Crate<T>; }
}

function half(float f): float { return f / 2; }
function weigh(Apple? a): int { return a == null ? 0 : a.grams; }
function heavier(Grower g, int grams): Apple { return g.grow(grams); }
function <T> show(T value, Shower<T> shower): string { return shower.show(value); }
function <T> holds(Object o): bool { return o isClassOf Crate<T>; }
function <T> crate(T item): Crate<T> { return new Crate<T>(item); }
function <T> count(T a): string { return "one"; }
function <T> count(T a, int b): string { return "two " + b; }
function <T> kind(Crate<T> c): string { return "crate"; }
function <T> kind(T[] a): string { return "array of " + a.length; }
function kind(Grower g): string { return "grower " + g.grow(1).grams; }
function grower(): Object { Grower g = grams -> new Apple(grams); return g; }
function <T> shower(string text): Object { return (Shower<T>) (value -> text); }
function isGrower(Object o): bool { return o isClassOf Grower; }
function async later(float f): Promise<Part> { return new Part(f / 4); }
