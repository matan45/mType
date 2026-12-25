// MYT-655: a store (an object or null) changes its own slot only.
class Animal {
    public int legs;
    public constructor(int legs) { this.legs = legs; }
}

Animal?[] herd = new Animal?[16];
herd[0] = null;
print("after null store: " + (herd[1] == null));
herd[3] = new Animal(4);
int filled = 0;
for (int i = 0; i < 16; i = i + 1) {
    if (herd[i] != null) { filled = filled + 1; }
}
print("filled: " + filled);
print("legs: " + herd[3]?.legs);
herd[3] = null;
print("cleared: " + (herd[3] == null));

// Expected output:
// after null store: true
// filled: 1
// legs: 4
// cleared: true
