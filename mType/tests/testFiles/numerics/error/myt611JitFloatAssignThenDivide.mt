// MYT-611: a float local set to 0.0 inside an `if` in a compiled loop is a
// zero divisor afterwards, and the division fails as in the interpreter. The
// store used to write integer 1's bits (4.94e-324), so the loop printed `inf`.
float t = 0.0;
float d = 2.0;
for (int i = 0; i < 3000; i = i + 1) {
    if (i == 600) { d = 0.0; }
    t = t + 1.5 / d;
}
print(t);
