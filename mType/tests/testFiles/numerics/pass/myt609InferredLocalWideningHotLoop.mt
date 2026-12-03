// MYT-609: type-inferred locals in JIT-compiled code: an inferred int
// compared with a float in a function called 300 times, and an inferred float
// accumulating ints in a loop that compiles on stack. The int is widened at
// compile time, so neither tier mixes int and float at run time.
function above(int i): bool {
    x = i;
    return x > 1.5;
}

function halfSum(int n): float {
    acc = 0.0;
    for (int i = 0; i < n; i = i + 1) {
        acc = acc + i % 4;
    }
    return acc / 2;
}

int count = 0;
for (int i = 0; i < 300; i = i + 1) {
    if (above(i)) {
        count = count + 1;
    }
}
print(count);
print(halfSum(3000));

// Expected output:
// 298
// 2250
