// MYT-722: the type of a bare static field was unknown, so a call on it was
// not checked: this compiled and failed at run time.
class Adder {
    public function add(int n): int { return n; }
}

class Registry {
    private static Adder current = new Adder();
    public static function run(): int {
        return current.add("x");
    }
}

print(Registry::run());
