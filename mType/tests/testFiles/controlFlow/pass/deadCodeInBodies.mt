// MYT-754: statements after a return were removed in functions, loops and case
// blocks, not in the blocks of match, a constructor and a default branch.
class Gate {
    public int kind;
    public constructor(int kind) {
        this.kind = kind;
        if (kind > 1) { this.kind = 1; return; print("never"); }
    }
}

function inDefault(int k): int {
    switch (k) {
        case 0: return 1;
        default: if (k > 2) { return 5; print("never"); } return 9;
    }
}

function inMatchCase(int k): int {
    match (k) {
        case 0 -> { return 10; print("never"); }
        default -> { return 30; }
    }
}

function inMatchDefault(int k): int {
    match (k) {
        case 0 -> { return 10; }
        default -> { if (k > 2) { return 20; print("never"); } return 30; }
    }
}

int sum = 0;
for (int i = 0; i < 2000; i++) {
    int k = i % 4;
    sum = sum + inDefault(k) + inMatchCase(k) + inMatchDefault(k) + new Gate(k).kind;
}
print(sum);
