// MYT-750: parameters that take null. The name of a call has no `?` of a parameter;
// one inside a type argument is in it, and version 2 has it elsewhere.
import * from "../../../../lib/exceptions/Exception.mt";

class Part {
    public int size;
    public constructor(int size) { this.size = size; }
}
class Crate<T> {
    public T? item;
    public constructor(T? item) { this.item = item; }
}
class Shop {
    public string made;
    public constructor(Part? part, float factor) { this.made = "part " + factor / 2; }
    public constructor(string name, float factor) { this.made = "name " + factor / 2; }
    public constructor(Part?[] parts) { this.made = "parts " + parts.length; }
    public constructor(Crate<Part?> crate, float factor, int count) { this.made = "crate " + (factor / 2 + count); }
    public constructor(string name, float factor, int count) { this.made = "name " + (factor / 2 + count); }

    public static function weigh(Part? part, float factor): string { return "part " + factor / 2; }
    public static function weigh(string name, float factor): string { return "name " + factor / 2; }
    public static function isNone(Part? part): bool { return part == null; }
    public static function second(Part? first, Part second): int { return second.size; }
    public static function same(Part? part): Part? { return part; }
    public static function all(Part?[] parts, float factor): string { return "all " + (factor / 2 + parts.length); }
    public static function unpack(Crate<Part?> crate, float factor): string { return "unpack " + factor / 2; }
    public static function unpack(string name, float factor): string { return "name " + factor / 2; }
    public static function <T> either(T? first, float factor): string { return "either " + factor / 2; }
    public static function <T> either(T? first, T second): string { return "both"; }
    public static function risky(Crate<Part?> crate, int n): int {
        try { if (n == 0) { throw new Exception("none"); } return 10 / n; } catch (Exception e) { return crate.item == null ? -1 : -2; }
    }

    public function price(Part? part, float factor): string { return "price " + factor / 2; }
    public function price(string name, float factor): string { return "name " + factor / 2; }
    public function pack(Crate<Part?> crate, float factor): string { return "pack " + factor / 2; }
}
// Overloads that differ in a `?`, or in what a type parameter stands for.
class Rack<T> {
    public constructor() { }
    public function put(T? item, float factor): string { return "factor " + factor / 2; }
    public function put(T? item, T other): string { return "other"; }
    public function own(T item): string { return this.put(item, 3) + " " + this.put(item, item); }
}
class Pairs {
    public constructor() { }
    public function of(Part? part, Crate<Part> crate): string { return "full"; }
    public function of(Part? part, Crate<Part?> crate): string { return "open"; }
}
interface Scale {
    function measure(Part? part, float factor): string;
}
class LibScale implements Scale {
    public constructor() { }
    public function measure(Part? part, float factor): string { return "lib " + factor / 2; }
}
function half(Part? part, float factor): string { return "half " + factor / 2; }
function half(string name, float factor): string { return "name " + factor / 2; }
function open(Crate<Part?> crate, float factor): string { return "open " + factor / 2; }
function divided(Crate<Part?> crate, int n): int {
    try { if (n == 0) { throw new Exception("none"); } return 20 / n; } catch (Exception e) { return crate.item == null ? -1 : -2; }
}
function measured(Scale scale): string { return scale.measure(null, 3); }
