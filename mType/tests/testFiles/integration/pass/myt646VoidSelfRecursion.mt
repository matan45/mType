// MYT-646: a void top-level self recursion crashed the same way once it was
// compiled: the self-recursive call site skipped the void result push too.

// A counter in a global: the function compiles in boxed mode.
int calls = 0;
function descend(int d): void {
    calls = calls + 1;
    if (d <= 0) { return; }
    descend(d - 1);
}
for (int k = 0; k < 20; k = k + 1) { descend(11); }
print("descend calls=" + calls);

// Locals only: the function stays unboxed and the recursive call is a self
// direct call. Depth 300 is past the JIT's native self-call depth, so the
// deepest calls take the fallback helper.
function descendPure(int d): void {
    if (d <= 0) { return; }
    descendPure(d - 1);
}
function runPure(int reps, int depth): int {
    for (int k = 0; k < reps; k = k + 1) { descendPure(depth); }
    return reps;
}
print("pure reps=" + runPure(40, 12));
print("pure deep reps=" + runPure(3, 300));

// Two void self calls in a row, the second after the first returned. The
// function tiers up in the middle of the recursion (753 calls).
int leaves = 0;
function walk(int d): void {
    if (d <= 0) {
        leaves = leaves + 1;
        return;
    }
    walk(d - 1);
    walk(d - 2);
}
walk(12);
print("walk leaves=" + leaves);

// Expected output:
// descend calls=240
// pure reps=40
// pure deep reps=3
// walk leaves=377
