// MYT-655: the array is created inside a loop that is OSR-compiled part way.
class Animal {
    public int legs;
}

function countNull(int rounds): int {
    int count = 0;
    for (int i = 0; i < rounds; i = i + 1) {
        Animal[] herd = new Animal[16];
        if (herd[15] == null) { count = count + 1; }
    }
    return count;
}

print(countNull(5000));

// Expected output:
// 5000
