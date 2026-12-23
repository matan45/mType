// MYT-646: a loop compiled by OSR that calls a void function. In a
// function (an unboxed frame) the missing void result corrupted the heap when
// the loop compiled at its 500th iteration.

function sink(int x): void { }
function loopWithVoidCall(int n): int {
    int acc = 0;
    for (int i = 0; i < n; i = i + 1) {
        sink(i);
        acc = acc + i;
    }
    return acc;
}
print("fn loop=" + loopWithVoidCall(2000));

// The void call sits in a branch of the loop body.
function noteEven(int x): void { }
function loopWithBranchCall(int n): int {
    int evens = 0;
    int i = 0;
    while (i < n) {
        if (i % 2 == 0) {
            noteEven(i);
            evens = evens + 1;
        }
        i = i + 1;
    }
    return evens;
}
print("branch loop=" + loopWithBranchCall(2000));

// A top-level loop (a boxed frame: it reads globals).
int total = 0;
function bump(int x): void { total = total + x; }
for (int i = 0; i < 2000; i = i + 1) { bump(i); }
print("top loop=" + total);

// Expected output:
// fn loop=1999000
// branch loop=1000
// top loop=1999000
