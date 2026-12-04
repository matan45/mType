// MYT-611: the first statement of a loop body follows the loop's own
// conditional branch, so a float literal stored there is exposed the same way
// as one inside an `if`. The inner loop runs inside the compiled outer loop.
float total = 0.0;
for (int i = 0; i < 3000; i = i + 1) {
    float x = 9.0;
    int k = 0;
    while (k < 2) {
        x = 0.25;
        k = k + 1;
    }
    total = total + x;
}
print(total);

// Expected output:
// 750
