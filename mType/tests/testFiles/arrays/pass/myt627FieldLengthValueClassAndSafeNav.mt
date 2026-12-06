// MYT-627: a value class's `length` field, `r?.length` on a nullable class
// receiver, and `rs[i].length` on the elements of a class array read the field.
value class Span {
    public int length;
    public constructor(int n) { this.length = n; }
    public function twice(): int { return this.length * 2; }
}
class Rope {
    public int length;
    public constructor(int n) { this.length = n; }
}

Span s = new Span(3);
print(s.length);
print(s.twice());

Rope? maybe = null;
print(maybe?.length);
Rope? some = new Rope(8);
print(some?.length);

Rope[] rs = new Rope[2];
rs[0] = new Rope(1);
rs[1] = new Rope(2);
print(rs[0].length + rs[1].length);
print(rs.length);

// Expected output:
// 3
// 6
// null
// 8
// 3
// 2
