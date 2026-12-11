// MYT-611: `string + object` prints the same text in JIT-compiled code as in
// the interpreter. Both functions are compiled after 300 calls. The JIT used
// to print an object as its first field ("p=1", "n=k").
class Point {
    public int px;
    public int py;
    public constructor(int a, int b) { this.px = a; this.py = b; }
}

class Named {
    public string name;
    public int value;
    public constructor(string n, int v) { this.name = n; this.value = v; }
}

function tagPoint(Point p): string {
    return "p=" + p;
}

function tagNamed(Named n): string {
    return "n=" + n;
}

Point pt = new Point(1, 2);
Named nm = new Named("k", 4);
string a = "";
string b = "";
for (int i = 0; i < 300; i = i + 1) {
    a = tagPoint(pt);
    b = tagNamed(nm);
}
print(a);
print(b);

// Expected output:
// p=<object>
// n=4
