// MYT-655: the default does not depend on the size (16 used to be the threshold).
class Animal {
    public int legs;
}

function allNull(int n): bool {
    Animal[] herd = new Animal[n];
    for (int i = 0; i < n; i = i + 1) {
        if (herd[i] != null) { return false; }
    }
    return true;
}

print("15: " + allNull(15));
print("16: " + allNull(16));
print("17: " + allNull(17));
print("64: " + allNull(64));

// Expected output:
// 15: true
// 16: true
// 17: true
// 64: true
