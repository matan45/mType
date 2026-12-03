// MYT-608: a float division by zero fails with "Division by zero" in both
// tiers. The interpreter's DIV_FLOAT checks the divisor; JIT-compiled code
// (a loop compiled on stack, and a function called 300 times) divided with a
// bare divsd and went on with infinity.
function ratio(float a, float d): float {
    return a / d;
}

float total = 0.0;
for (int i = 0; i < 300; i = i + 1) {
    total = total + ratio(1.5, 2.0);
}
for (int i = 0; i < 3000; i = i + 1) {
    float d = 2.0 - (i / 2999) * 2.0;
    total = total + 1.5 / d;
}
print(total);
