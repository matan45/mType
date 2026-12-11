// MYT-606: an object literal keeps its elements' identity at any size. A
// typed object array of 16+ elements may use field-copying (SoA) storage;
// a literal must not, or `a[0]` would stop being the object it was built
// from.
class Num { public int v; public constructor(int v) { this.v = v; } }

Num n = new Num(1);
Num[] a = [n, new Num(2), new Num(3), new Num(4), new Num(5), new Num(6), new Num(7), new Num(8),
           new Num(9), new Num(10), new Num(11), new Num(12), new Num(13), new Num(14), new Num(15),
           new Num(16)];
n.v = 99;
print(a[0].v);
print(a isClassOf Num[]);
print(a.length);

// Expected output:
// 99
// true
// 16
