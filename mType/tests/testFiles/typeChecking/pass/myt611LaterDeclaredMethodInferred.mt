// MYT-611: a local initialized from a method declared further down the class
// (or called by its bare name) still takes that method's return type.
class Worker {
    public constructor() {}
    public function run(): string {
        x = this.later();
        y = label();
        return y + twice(x);
    }
    public function twice(int v): int { return v * 2; }
    public function later(): int { return 20; }
    public function label(): string { return "ab"; }
}

print(new Worker().run());

// Expected output:
// ab40
