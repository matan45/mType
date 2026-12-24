// A constructor that starts with this(...) leaves the parent's constructor and
// the initial values of the fields to the one it calls. Both ran twice, and a
// final field with an initial value was an error.
class Steps {
    public static int count = 0;
    public static function next(string name): int {
        Steps::count = Steps::count + 1;
        print(name + " " + Steps::count);
        return Steps::count;
    }
}

class Base {
    public int first = Steps::next("base field");
    public constructor() { print("Base()"); }
    public constructor(int n) { print("Base(" + n + ")"); }
}

class Kid extends Base {
    public final int id = Steps::next("kid field");
    public int size;
    public constructor() { this(5); print("Kid()"); }
    public constructor(int size) { this.size = size; print("Kid(int)"); }
    public constructor(string text) { this(); this.size = this.size + 1; print("Kid(string)"); }
}

// Its parent has no constructor without parameters: only the last one calls it.
class Named extends Kid {
    public string name;
    public constructor(string name) : super(9) { this.name = name; }
}
class Twin extends Named {
    public constructor() { this("twin"); }
    public constructor(string name) : super(name) { print("Twin(string)"); }
}

Kid kid = new Kid();
print(kid.first + " " + kid.id + " " + kid.size);
Kid other = new Kid("x");
print(other.first + " " + other.id + " " + other.size);
Twin twin = new Twin();
print(twin.name + " " + twin.first + " " + twin.id + " " + twin.size);

// Often enough for compiled code.
class Point {
    public final int scale = 2;
    public int x;
    public int y = 1;
    public constructor(int x) { this(x, 3); }
    public constructor(int x, int y) { this.x = x; this.y = y; }
    public function sum(): int { return (this.x + this.y) * this.scale; }
}
int total = 0;
for (int i = 0; i < 3000; i++) { total = total + new Point(i).sum(); }
print(total);
