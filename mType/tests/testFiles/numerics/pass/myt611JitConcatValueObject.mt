// MYT-611: `string + value object` in JIT-compiled code prints what the
// interpreter prints: the class name for a value class with several fields.
value class Pair {
    public int a;
    public int b;
    public constructor(int a, int b) { this.a = a; this.b = b; }
}

function tag(Pair p): string {
    return "v=" + p;
}

Pair pair = new Pair(3, 4);
string s = "";
for (int i = 0; i < 300; i = i + 1) {
    s = tag(pair);
}
print(s);

// Expected output:
// v=<Pair>
