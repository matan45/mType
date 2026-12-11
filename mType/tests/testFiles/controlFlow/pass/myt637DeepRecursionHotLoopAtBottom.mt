// MYT-637: a recursion of 900 frames with a hot loop at the bottom. Under the
// JIT the self-recursive frames (~4 KB each, `work` inlined) ran on the
// native stack, and from ~250 deep the 1 MB stack overflowed: the process
// died with 0xC00000FD and no message. The JIT now also counts the native
// stack bytes left; deeper calls run in the interpreter.

function work(int x): int {
    int t = 0;
    for (int r = 0; r < 300000; r = r + 1) {
        t = t + (r % 7);
    }
    return t + x;
}

function nest(int d): int {
    if (d == 0) {
        return work(1);
    }
    return nest(d - 1);
}

print("depth 900: " + nest(900));
print("depth 250: " + nest(250));

// Expected output:
// depth 900: 899998
// depth 250: 899998
