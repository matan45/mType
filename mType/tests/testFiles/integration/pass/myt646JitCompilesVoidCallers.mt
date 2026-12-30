// MYT-646: the shapes the callback test checks are JIT-compiled (a void
// caller and callee, a void self direct call, and an OSR loop with a void
// call in an unboxed frame). The stack-floor guard turns a future stack-model
// imbalance into a bailout, so output alone would not catch a regression.

function voidCallee(int x): void { }
function voidCaller(int x): void { voidCallee(x); }
for (int i = 0; i < 200; i = i + 1) { voidCaller(i); }
print("void caller ok");

function descendPure(int d): void {
    if (d <= 0) { return; }
    descendPure(d - 1);
}
function runPure(int reps): int {
    for (int k = 0; k < reps; k = k + 1) { descendPure(12); }
    return reps;
}
print("self direct reps=" + runPure(40));

function sink(int x): void { }
function loopWithVoidCall(int n): int {
    int acc = 0;
    for (int i = 0; i < n; i = i + 1) {
        sink(i);
        acc = acc + i;
    }
    return acc;
}
print("osr loop=" + loopWithVoidCall(2000));

// Expected output:
// void caller ok
// self direct reps=40
// osr loop=1999000
