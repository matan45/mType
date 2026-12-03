// MYT-610: field initializers run in the constructor's bytecode, so a class
// with one cannot take the trivial fast path. `int x = 7;` with an empty or
// arguments-only constructor used to read 0 (and the string null).
class G {
    public int x = 7;
    public string label = "g";
    public constructor() {}
}

class G2 {
    public int x = 7;
    public int k;
    public constructor(int k) {}
}

function readG(): int {
    return new G().x;
}

print(new G().x);
print(new G().label);
G2 g2 = new G2(3);
print(g2.x);
print(g2.k);
int s = 0;
for (int i = 0; i < 200; i = i + 1) {
    s = s + readG();
}
print(s);
int t = 0;
for (int i = 0; i < 3000; i = i + 1) {
    t = t + new G2(i).x;
}
print(t);

// Expected output:
// 7
// g
// 7
// 3
// 1400
// 21000
