// The value of an assignment is what was stored, for every kind of target.

value class Point {
    public int x;
    public constructor(int x) { this.x = x; }
}

class Base {
    protected int stock = 10;
}

class Shop extends Base {
    public static int sold = 1;
    public static float rate = 1.5;
    public int v = 1;
    public Point p = new Point(1);

    public function run(): void {
        int a = (sold = 4);
        int b = (sold += 3);
        int c = (Shop::sold -= 2);
        print("static " + a + " " + b + " " + c + " " + sold);
        int d = (super.stock = 6);
        int e = (super.stock += 5);
        print("super " + d + " " + e + " " + this.stock);
        int f = (v = 8);
        int g = (this.v *= 2);
        int h = (p.x += 30);
        print("field " + f + " " + g + " " + h + " " + this.v + " " + p.x);
    }
}

int[] a = [1, 2, 3];
int[][] m = [[1, 2], [3, 4]];
string[] s = ["a", "b"];
float[] f = [0.0, 0.0];
Shop[] shops = [new Shop(), new Shop()];

int x = (a[0] = 5);
int y = (a[1] += 5);
int z = 1 + (a[2] *= 5);
print("element " + x + " " + y + " " + z);
x = y = a[0] = 9;
print("chain " + x + " " + y + " " + a[0]);
if ((a[0] = 5) == 5) {
    print("condition " + a[0]);
}
int sum = 0;
int k = 0;
while ((a[k] -= 1) > 3) {
    sum += a[k];
}
print("loop " + sum + " " + a[0]);
int cell = (m[1][0] += 40);
int[] row = (m[0] = [7, 8]);
print("row " + cell + " " + row[1] + " " + m[0][0]);
string word = (s[1] += "!");
print("string " + word + s[1]);
// An int stored in a float element is a float, and so is the value.
float wide = (f[0] = 3);
print("float " + wide + " " + (f[1] += 2));

// Several assignments of different types in one expression.
function join(int number, string text, bool flag): string { return number + text + flag; }
Shop first = shops[0];
bool[] flags = [false];
string mixed = (a[2] = 5) + (s[0] = "x") + (first.v = 7) + (Shop::rate = 2.5);
mixed += (first.v += 1) + (s[0] += "y");
print("mixed " + mixed + " " + join(a[2] = 3, s[0] = "q", flags[0] = true));
Shop::rate = 1.5;
first.v = 1;

string trace = "";
function shop(int index): Shop { trace += "shop "; return shops[index]; }
function shopsOf(): Shop[] { trace += "array "; return shops; }
function value(int v): int { trace += "value "; return v; }

int stored = (shop(0).v = value(3));
stored += (shopsOf()[1].v = value(4));
stored += (shopsOf()[1].v += value(5));
print("order " + trace + stored);
int viaPoint = (shops[1].p.x += 6);
print("value object " + viaPoint + " " + shops[1].p.x);

function twice(int v): int { return v * 2; }
int i = 0;
print("argument " + twice(a[i++] += 1) + " i=" + i);
int inTernary = i == 1 ? (a[i] = 50) : (a[0] = 60);
print("ternary " + inTernary + " " + a[1]);

Shop::rate = 2;
float rate = (Shop::rate += 1);
print("static float " + rate);
new Shop().run();
int counted = 0;
for (int n = 0; n < 3; Shop::sold += n) {
    n++;
    counted++;
}
print("for update " + counted + " " + Shop::sold);
