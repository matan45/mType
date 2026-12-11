// MYT-611: the same float-literal store after a branch, in functions compiled
// as a whole (called 300 times): the first statement of a `while` body and the
// body of an `if`. Both used to return 4.94066e-324 (the bits of integer 1).
function pick(int n): float {
    float x = 9.0;
    int k = 0;
    while (k < n) {
        x = 0.5;
        k = k + 1;
    }
    return x;
}

function sel(bool c): float {
    float r = 4.0;
    if (c) { r = 2.5; }
    return r;
}

float total = 0.0;
for (int i = 0; i < 300; i = i + 1) {
    total = total + pick(3) + sel(true);
}
print(total);
print(pick(2));
print(sel(true));
print(sel(false));

// Expected output:
// 900
// 0.5
// 2.5
// 4
