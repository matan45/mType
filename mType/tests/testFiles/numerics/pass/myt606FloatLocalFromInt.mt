// MYT-606: an int stored into a float local or global is a float, so float
// division and comparisons work on it. It used to stay an int: `f / 4` was
// integer division and `f > 1.5` failed with "GT requires numeric operands".
function half(): float {
    float local = 7;
    return local / 2;
}

float f = 2;
print(f / 4);
print(f > 1.5);
print(f == 2.0);
int i = 9;
f = i;
print(f / 2);
f = 3;
f += 1;
print(f / 8);
print(half());

// Expected output:
// 0.5
// true
// true
// 4.5
// 0.5
// 3.5
