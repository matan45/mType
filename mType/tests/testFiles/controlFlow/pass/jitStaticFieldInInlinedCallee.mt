// MYT-738: a small callee that reads or writes a static field was inlined into
// compiled code without the read or the write: a wrong value, a lost store or a
// crash.
class Counter {
    public static int count = 1;
    public static bool on = false;
    public int own = 2;
    public constructor() {}
    public static function next(int n): int { return Counter::count * 3 + n; }
    public static function bump(): void { Counter::count = Counter::count + 1; }
    public static function isOn(): bool { return Counter::on; }
    public function total(): int { return Counter::count + this.own; }
}
class Guard { public static function isZero(string label): bool { return Counter::next(60) == 0; } }
function addTo(int n): int { Counter::count = Counter::count + n; return Counter::count; }

Counter c = new Counter();
int t = 0;
int zeros = 0;
int ons = 0;
for (int i = 0; i < 900; i++) {
    if (Guard::isZero("a")) { zeros++; }
    Counter::bump();
    t = (t + Counter::next(i) + c.total() + addTo(i % 3)) % 1000003;
    Counter::on = i % 2 == 0;
    if (Counter::isOn()) { ons++; }
}
print(t + " " + zeros + " " + ons + " " + Counter::count);
