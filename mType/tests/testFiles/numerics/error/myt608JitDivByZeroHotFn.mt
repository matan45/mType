// MYT-608: integer division by zero in a JIT-compiled function raises the
// interpreter's "Division by zero". The JIT helper used to throw a C++
// exception through the compiled frame, which ended the process silently.
function div(int a, int b): int {
    return a / b;
}

int sum = 0;
for (int r = 0; r < 300; r = r + 1) {
    int b = 1;
    if (r == 299) { b = 0; }
    sum = sum + div(10, b);
}
print(sum);
