// The same for a static field.
class Counter {
    private static int count = 3;
    public static function get(): int { return Counter::count; }
}
print(Counter::get());
Counter::count = 5;
