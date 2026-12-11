// MYT-611: unary minus on a float in JIT-compiled code is a float negation.
// It was compiled as an integer `neg` of the double's bits and typed int, so
// `total + neg(2.0)` failed with an int/float mismatch once neg was compiled.
function neg(float f): float {
    return -f;
}

float total = 0.0;
for (int i = 0; i < 300; i = i + 1) {
    total = total + neg(2.0);
}
print(total);
print(neg(-0.5));

float s = 0.0;
float step = 1.5;
for (int i = 0; i < 3000; i = i + 1) {
    float flipped = -step;
    s = s + flipped;
}
print(s);

// Expected output:
// -600
// 0.5
// -4500
