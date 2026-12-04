// MYT-611: a float local assigned a literal inside an `if` keeps that value in
// JIT-compiled code. The branch popped its condition but left the condition's
// cached register on the operand-stack slot; the literal pushed into the same
// slot did not replace it, so the store wrote the condition (integer 1) into
// the float. Once the loop was compiled, `d == 1.0` was never true again.
float t = 0.0;
float d = 2.0;
for (int i = 0; i < 3000; i = i + 1) {
    if (i >= 0) { d = 1.0; }
    if (d == 1.0) { t = t + 1.0; }
}
print(t);
print(d);

// Expected output:
// 3000
// 1
