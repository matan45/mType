// MYT-627: `x.length` reads the field when x is a class with a field named
// `length`, whatever x is: a parameter, a local, a top-level variable, a call
// result, a field of another object. Only an array has an array length.
class Rope {
    public int length;
    public constructor(int n) { this.length = n; }
}
class Holder {
    public Rope rope;
    public constructor(Rope r) { this.rope = r; }
}
function show(Rope r): int { return r.length; }
function make(int n): Rope { return new Rope(n); }
function local(): int {
    Rope x = new Rope(4);
    return x.length;
}

Rope r = new Rope(7);
print(show(r));
print(local());
print(r.length);
print(make(9).length);
Holder h = new Holder(new Rope(11));
print(h.rope.length);
int total = r.length + h.rope.length;
print(total);

// Expected output:
// 7
// 4
// 7
// 9
// 11
// 18
