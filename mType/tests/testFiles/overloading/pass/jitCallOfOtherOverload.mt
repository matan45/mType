// A function without parameters that calls its overload with one is not
// recursive: compiled code took the call for a call of itself and never ended.
function tail(int p): int { return p + 1; }
function tail(): int { return tail(tail(3)); }

function inner(int p): int { return p + 2; }
function inner(): int { return inner(3) + inner(4); }

function down(int n): int {
    if (n == 0) { return 5; }
    return down(n - 1);
}
function down(): int { return down(3); }

function hot(int n): int {
    int sum = 0;
    for (int i = 0; i < n; i++) {
        sum = sum + tail() + inner() + down();
    }
    return sum;
}
print(hot(3000));
