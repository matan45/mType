// A type parameter has the fields of its bound.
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

function <T extends Named> read(T item): int { return item.count; }
