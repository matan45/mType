// It read null: ARRAY_GET_FIELD did not say that there is no such field.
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

Child[] row = [new Child()];
print(row[0].nope);
