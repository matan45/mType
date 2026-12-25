// A call chooses among the overloads that the code around it may call.
class Safe {
    public string made;
    public constructor(int n) { this.made = "public int"; }
    private constructor(float f) { this.made = "private float"; }
    protected constructor(string s) { this.made = "protected string"; }

    public function open(float f): string { return "public float"; }
    private function open(int n): string { return "private int"; }

    public static function of(float f): string { return "static float"; }
    private static function of(int n): string { return "static int"; }

    public function read(Object o): string { return "public Object"; }
    protected function read(string s): string { return "protected string"; }

    public function inside(): string { return this.open(1) + ", " + open(1) + ", " + Safe::of(1) + ", " + of(1); }
    public static function own(): string { return new Safe(1.5).made + ", " + new Safe("s").made; }
}

class Kid extends Safe {
    public constructor(string s) : super(s) { }
    public constructor() : super(2) { }
    public function inherited(): string { return this.open(1) + ", " + super.open(1) + ", " + this.read("s") + ", " + super.read("s"); }
    public static function outside(): string { return Safe::of(1); }
}

Safe safe = new Safe(1);
print(safe.made);
print(safe.open(1));
print(Safe::of(1));
print(safe.inside());
print(Safe::own());
print(new Kid("s").made + ", " + new Kid().made);
print(new Kid().inherited());
print(Kid::outside());
