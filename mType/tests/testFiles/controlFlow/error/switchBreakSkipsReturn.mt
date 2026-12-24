// The break leaves the switch before the return, so n = 1 returns nothing. The
// case counted as one that returns, and the function gave null.
function name(int n): string {
    switch (n) {
        case 1: if (n > 0) { break; } return "one";
        default: return "other";
    }
}
print(name(1));
