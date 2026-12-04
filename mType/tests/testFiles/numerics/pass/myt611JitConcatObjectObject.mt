// MYT-611: `object + object` concatenates in JIT-compiled code as it does in
// the interpreter. Compiled, it used to fail with "Invalid binary operation".
class Point {
    public int px;
    public int py;
    public constructor(int a, int b) { this.px = a; this.py = b; }
}

function both(Point p, Point q): Object {
    return p + q;
}

Point pt = new Point(1, 2);
Object r = pt;
for (int i = 0; i < 300; i = i + 1) {
    r = both(pt, pt);
}
print(r);

// Expected output:
// <object><object>
