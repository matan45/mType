// The deadline of the test harness (MYT-683): the toString() that a
// concatenation calls never gives control back.
class Endless {
    public constructor() { }
    @Override
    public function toString(): string {
        int n = 0;
        while (true) { n = n + 1; }
        return "never";
    }
}

print("before");
print("text: " + new Endless());
