// MYT-611: `++` and `--` on a float in a compiled loop add and subtract 1.0.
// They were compiled as integer inc/dec of the double's bits, so the counters
// stopped moving after the loop was compiled (500 and 2500 here).
float up = 0.0;
for (int i = 0; i < 3000; i = i + 1) {
    up++;
}
print(up);

float down = 3000.0;
for (int i = 0; i < 3000; i = i + 1) {
    down--;
}
print(down);

int n = 0;
for (int i = 0; i < 3000; i = i + 1) {
    n++;
    n++;
    n--;
}
print(n);

// Expected output:
// 3000
// 0
// 3000
