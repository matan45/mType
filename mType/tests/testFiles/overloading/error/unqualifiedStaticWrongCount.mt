// MYT-750: the class's own static called with another number of arguments, by
// its name alone: reported as Counter::next() is.
class Counter {
    private static function next(int n): int { return n + 1; }
    public static function start(): int { return next(); }
}
print(Counter::start());
