// `length` of a string was compiled as an array's and failed when it ran.
interface Named { function name(): string; }

class Base {
    public static int total = 7;
    public int count = 1;
    public constructor() {}
}

class Child extends Base implements Named {
    public Base other = new Base();
    public constructor(): super() {}
    public function name(): string { return "child"; }
    public function up(): int { return super.count; }
}

string s = "abc";
print(s.length);
