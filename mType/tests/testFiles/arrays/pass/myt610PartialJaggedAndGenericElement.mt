// MYT-610: every level of a `new` multi-dimensional array is typed, for
// partial (jagged) dimensions, primitive and object elements, three
// dimensions and generic element types alike. Jagged levels used to be
// named "Array" (`new Num[2][]` was an Array[]).
class Num {
    public int v;
    public constructor(int v) { this.v = v; }
}

class Bx<T> {
    public T value;
    public constructor(T value) { this.value = value; }
}

Num[][] j = new Num[2][];
print(j isClassOf Num[][]);
j[0] = new Num[4];
print(j[0].length);
print(j[0] isClassOf Num[]);

int[][] ji = new int[2][];
print(ji isClassOf int[][]);
int[][] fi = new int[2][3];
print(fi isClassOf int[][]);
print(fi[0] isClassOf int[]);

float[][][] f3 = new float[2][3][4];
print(f3 isClassOf float[][][]);
print(f3[1] isClassOf float[][]);
Num[][][] n3 = new Num[2][2][2];
print(n3 isClassOf Num[][][]);
print(n3[0] isClassOf Num[][]);
print(n3[0][1] isClassOf Num[]);

Bx<Num>[][] bx = new Bx<Num>[2][2];
print(bx isClassOf Bx<Num>[][]);
print(bx[0] isClassOf Bx<Num>[]);
bx[1][0] = new Bx<Num>(new Num(5));
print(bx[1][0].value.v);

// Expected output:
// true
// 4
// true
// true
// true
// true
// true
// true
// true
// true
// true
// true
// true
// 5
