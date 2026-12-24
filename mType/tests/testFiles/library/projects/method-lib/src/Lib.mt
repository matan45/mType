// Overloaded methods a program calls in a library.
interface Num { function run(int n): int; }
interface Sup { function get(): int; }

class Press {
    public string made;
    public constructor() { this.made = "none"; }
    public constructor(string s) { this.made = "string " + s; }
    public constructor(float f) { this.made = "float " + (f / 2); }

    public function put(string s): string { return "string " + s; }
    public function put(float f): string { return "float " + (f / 2); }
    public function put(Object o): string { return "object"; }
    public function lend(Sup f): string { return "sup " + f.get(); }
    public function lend(Num f): string { return "num " + f.run(3); }
    public function all(string[] a): string { return "strings " + a.length; }
    public function all(float[] a): string { return "floats " + (a[0] / 2); }
    public function draw(Press p): int { return 1; }
    public function draw(Press[] all): int { return all.length * 10; }
    public function pair(string a, Press? p): string { return a + (p == null); }
    public function pair(float a, Press p): string { return (a / 2) + p.made; }

    public static function of(string s): string { return "string " + s; }
    public static function of(float f): string { return "float " + (f / 2); }
    public static function lent(Sup f): string { return "sup " + f.get(); }
    public static function lent(Num f): string { return "num " + f.run(4); }
}

abstract class Shape {
    public constructor() { }
    public abstract function scale(string s): string;
    public abstract function scale(float f): string;
}
