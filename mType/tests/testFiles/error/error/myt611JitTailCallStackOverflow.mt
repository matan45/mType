// MYT-611: a self tail-recursive function, compiled after 300 calls, runs its
// recursion as a loop. Past the call-stack limit it reports the interpreter's
// stack overflow. The compiled code used to throw the error through its own
// frame, which has no unwind data, and the process ended without a message.
function down(int n): int {
    if (n == 0) { return 0; }
    return down(n - 1);
}

int t = 0;
for (int i = 0; i < 300; i = i + 1) {
    t = t + down(5);
}
print(t);
print(down(100000));
