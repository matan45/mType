// MYT-611: a method that recurses past the call-stack limit after it was
// compiled reports the stack overflow, as in the interpreter.
class Counter {
    public constructor() {}
    public function down(int n): int {
        if (n == 0) { return 0; }
        return 1 + this.down(n - 1);
    }
}

Counter c = new Counter();
int t = 0;
for (int i = 0; i < 300; i = i + 1) {
    t = t + c.down(5);
}
print(t);
print(c.down(100000));
