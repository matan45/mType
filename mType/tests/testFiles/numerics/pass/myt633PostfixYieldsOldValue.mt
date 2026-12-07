// MYT-633: postfix `x++` / `x--` yields the value before the change, prefix
// `++x` / `--x` the value after it, on every kind of operand (as in Java, C#
// and C). Postfix used to yield the new value: the store leaves what it
// stored. Fixed with it: `a[i]++` stored nothing, and `C::s++` read as a
// value left none on the stack.

class Counter {
    public int f = 0;
    public float g = 0.5;
    public int n = 10;
    public static int s = 0;

    public function postBare(): int { return n++; }
    public function preBare(): int { return ++n; }
    public function postThis(): int { return this.n--; }
    public function postStatic(): int { return s++; }
}

value class Point {
    public int x;
    constructor(int x) { this.x = x; }
}

function postReturn(int v): int {
    int w = v;
    return w++;
}

int hits = 0;
function hit(): int { return hits++; }

// Locals.
int a = 0;
int b = a++;
print("local post " + b + " " + a);
int c = ++a;
print("local pre " + c + " " + a);
int d = a--;
print("local post dec " + d + " " + a);
int e = --a;
print("local pre dec " + e + " " + a);
float fl = 1.5;
float fo = fl++;
print("float post " + fo + " " + fl);

// A postfix index is the old index.
int[] xs = [10, 20, 30];
int i = 0;
print("index " + xs[i++] + " " + xs[i++] + " " + i);

// Array elements: stored, and the index is evaluated once.
xs[0]++;
print("element stmt " + xs[0]);
int old = xs[1]++;
print("element post " + old + " " + xs[1]);
int neu = ++xs[2];
print("element pre " + neu + " " + xs[2]);
int j = 0;
xs[j++]++;
print("element index once " + xs[0] + " " + j);
int[][] grid = [[1, 2], [3, 4]];
grid[1][0]++;
int g2 = grid[0][1]--;
print("grid " + grid[1][0] + " " + g2 + " " + grid[0][1]);

// Fields: through an object, a bare name and `this`.
Counter k = new Counter();
int f0 = k.f++;
print("field post " + f0 + " " + k.f);
int f1 = ++k.f;
print("field pre " + f1 + " " + k.f);
float g0 = k.g--;
print("float field post " + g0 + " " + k.g);
print("bare field " + k.postBare() + " " + k.preBare() + " " + k.postThis() + " " + k.n);

// Static fields: read as a value, and as a statement.
int s0 = Counter::s++;
print("static post " + s0 + " " + Counter::s);
int s1 = ++Counter::s;
print("static pre " + s1 + " " + Counter::s);
print("bare static " + k.postStatic() + " " + Counter::s);
Counter::s++;
print("static stmt " + Counter::s);

// A value object's field is written back.
Point p = new Point(5);
int px = p.x++;
print("value post " + px + " " + p.x);
int py = ++p.x;
print("value pre " + py + " " + p.x);

// A return value, and a global read in a function.
print("return post " + postReturn(7));
print("global " + hit() + " " + hit() + " " + hits);

// A for loop's update: a local, and a static field.
int sum = 0;
for (int q = 0; q < 5; q++) {
    sum = sum + q;
}
print("loop " + sum);
Counter::s = 0;
for (int r = 0; r < 3; Counter::s++) {
    r = r + 1;
}
print("static update " + Counter::s);

// Expected output:
// local post 0 1
// local pre 2 2
// local post dec 2 1
// local pre dec 0 0
// float post 1.5 2.5
// index 10 20 2
// element stmt 11
// element post 20 21
// element pre 31 31
// element index once 12 1
// grid 4 2 1
// field post 0 1
// field pre 2 2
// float field post 0.5 -0.5
// bare field 10 12 12 11
// static post 0 1
// static pre 2 2
// bare static 2 3
// static stmt 4
// value post 5 6
// value pre 7 7
// return post 7
// global 0 1 2
// loop 10
// static update 3
