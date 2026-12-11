// MYT-612: a lambda that reassigns its own parameter (or a local) reads the
// new value back. The store went to the stack only while the read looked at
// the lambda frame's shared frame first, which still held the argument.
interface F { function apply(int x): int; }

function run(): int {
    F h = (x) -> {
        int y = x;
        y = y + 10;
        x = x + 1;
        return x + y;
    };
    return h.apply(1);
}

F f = (x) -> { x = x + 1; return x; };
print(f.apply(1));
int last = 0;
for (int i = 0; i < 300; i = i + 1) {
    last = run();
}
print(last);

// Expected output:
// 2
// 13
