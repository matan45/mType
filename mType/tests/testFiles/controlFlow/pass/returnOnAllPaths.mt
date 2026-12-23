// Bodies that never reach their end need no return there.
interface Shape { function area(): int; }
class Sq implements Shape { public function area(): int { return 4; } }
class Dot implements Shape { public function area(): int { return 0; } }
interface Op { function apply(int x): int; }

function endless(int n): int {
    while (true) {
        if (n > 3) { return n; }
        n = n + 1;
    }
}
function endlessFor(int n): int {
    for (;;) {
        // This break ends the switch, not the loop.
        switch (n) {
            case 1: n = 2; break;
            default: return n * 10;
        }
    }
}
function endlessDo(int n): int {
    do {
        for (int i = 0; i < 9; i++) { if (i == n) { break; } }
        n = n + 1;
        if (n > 5) { return n; }
    } while (true);
}
function byType(Shape s): string {
    match (s) {
        case Sq q -> { return "square " + q.area(); }
        default -> { return "other"; }
    }
}
function branches(int n): string {
    if (n > 0) { return "plus"; } else if (n < 0) { return "minus"; } else { return "zero"; }
}
class Counter {
    public function next(int n): int { while (true) { n = n + 1; if (n % 7 == 0) { return n; } } }
}

print(endless(1));
print(endlessFor(1));
print(endlessDo(1));
print(byType(new Sq()) + ", " + byType(new Dot()));
print(branches(1) + branches(-1) + branches(0));
print(new Counter().next(8));
Op op = x -> { if (x > 3) { return 1; } return 0; };
print(op.apply(1) + op.apply(5));
