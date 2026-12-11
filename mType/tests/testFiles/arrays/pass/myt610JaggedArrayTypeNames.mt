// MYT-610: `new` multi-dimensional object arrays carry their element type at
// every level, as array literals do (MYT-606): the rows of `new Num[2][3]`
// are Num[], so the array is a Num[][] for isClassOf and casts. Every level
// but the innermost used to be named "Array", so `g isClassOf Num[][]` was
// false and `(Num[][]) o` threw.
class Num {
    public int v;
    public constructor(int v) { this.v = v; }
}

Num[][] g = new Num[2][3];
print(g isClassOf Num[][]);
print(g[0] isClassOf Num[]);
print(g isClassOf Num[]);
Object o = g;
Num[][] back = (Num[][]) o;
print(back.length);
print(back[1].length);
g[1][2] = new Num(7);
print(back[1][2].v);

// Expected output:
// true
// true
// false
// 2
// 3
// 7
