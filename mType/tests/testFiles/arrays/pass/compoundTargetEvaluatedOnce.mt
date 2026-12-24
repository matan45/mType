// `target op= value` evaluates its target once, before the value.
// Every line prints what was evaluated, in order, and then the result.

string trace = "";

function at(string name, int index): int {
    trace += name + " ";
    return index;
}

function report(string label, string result): void {
    print(label + ": " + trace + "-> " + result);
    trace = "";
}

value class Point {
    public int x;
    public int y;
    public constructor(int x, int y) { this.x = x; this.y = y; }
}

class Cell {
    public int v;
    public string s = "s";
    public Point p;
    public int[] row = [1, 2, 3];
    public constructor(int v) { this.v = v; this.p = new Point(v, v); }
}

int[] numbers = [10, 20, 30];
int[][] grid = [[1, 2], [3, 4]];
string[] words = ["a", "b", "c"];
float[] floats = [1.5, 2.5];
Cell[] cells = [new Cell(1), new Cell(2)];
Point[] points = [new Point(1, 1), new Point(2, 2)];
Cell holder = new Cell(5);

function numbersOf(): int[] {
    trace += "array ";
    return numbers;
}

function holderOf(): Cell {
    trace += "holder ";
    return holder;
}

// The index has an effect.
int i = 0;
numbers[i++] += 7;
report("a[i++] +=", numbers[0] + " i=" + i);
i = 0;
numbers[++i] -= 5;
report("a[++i] -=", numbers[1] + " i=" + i);
i = 2;
numbers[i--] *= 2;
report("a[i--] *=", numbers[2] + " i=" + i);
numbers[at("index", 2)] /= 4;
report("a[f()] /=", "" + numbers[2]);
numbers[at("index", 2)] %= 4;
report("a[f()] %=", "" + numbers[2]);

// The array has an effect; the value comes last.
numbersOf()[at("index", 1)] += at("value", 3);
report("f()[g()] += h()", "" + numbers[1]);

// Rows and elements of rows.
grid[at("row", 1)][at("column", 0)] += 10;
report("m[f()][g()] +=", "" + grid[1][0]);
i = 0;
grid[i++][i++] *= 9;
report("m[i++][i++] *=", grid[0][1] + " i=" + i);

// Strings and floats.
i = 0;
words[i++] += "!";
words[i++] += 1;
report("s[i++] +=", words[0] + words[1] + words[2] + " i=" + i);
i = 0;
floats[i++] += 1;
floats[i++] *= 2;
report("f[i++] +=", floats[0] + " " + floats[1] + " i=" + i);

// An array in a field.
holderOf().row[at("index", 2)] += 4;
report("f().row[g()] +=", "" + holder.row[2]);

// A field of an element, an object and a value object.
i = 0;
cells[i++].v += 2;
cells[i++].s += "?";
report("cells[i++].v +=", cells[0].v + cells[1].s + " i=" + i);
i = 0;
points[i++].x += 2;
points[i++].y -= 2;
report("points[i++].x +=", points[0].x + " " + points[1].y + " i=" + i);

// A compound assignment as the index of another.
int[] outer = [1, 1, 1, 1];
int[] inner = [0, 5];
i = 0;
outer[inner[i++] += 1] += 2;
report("a[b[i++] += 1] +=", outer[0] + " " + outer[1] + " " + outer[2] + " " + inner[0] + " i=" + i);

// ... and as the value of another.
i = 0;
int j = 1;
outer[i++] += (inner[j--] += 1);
report("a[i++] += (b[j--] += 1)", outer[0] + " " + inner[1] + " i=" + i + " j=" + j);

// The array variable is replaced while the target is evaluated: the array
// that was there first is read and written.
int[] first = [1, 2];
int[] second = [100, 200];
int[] current = first;
function swapped(): int {
    current = second;
    return 0;
}
current[swapped()] += 5;
report("a[f()] +=, f replaces a", first[0] + " " + second[0]);
current = first;
current[swapped()]++;
report("a[f()]++, f replaces a", first[0] + " " + second[0]);

// The value changes the index variable: the target is evaluated already.
i = 0;
int[] order = [1, 2, 3];
order[i] += (i = 2);
report("a[i] += (i = 2)", order[0] + " " + order[2] + " i=" + i);

// ++ and -- on the same targets.
i = 0;
int before = numbers[i++]++;
int after = ++numbers[i++];
report("a[i++]++", before + " " + after + " i=" + i);
i = 0;
before = cells[i++].v--;
after = --cells[i++].v;
report("cells[i++].v--", before + " " + after + " i=" + i);
i = 0;
points[i++].x++;
--points[i++].y;
report("points[i++].x++", points[0].x + " " + points[1].y + " i=" + i);

// In a lambda and in a for update.
interface Step { function run(): void; }
int[] calls = [0];
Step step = () -> {
    int k = 0;
    numbers[k++] += 1;
    numbers[k++] += 1;
    calls[0] += k;
};
step.run();
report("in a lambda", numbers[0] + " " + numbers[1] + " " + calls[0]);
int[] marks = [0, 0, 0, 0];
int m = 0;
for (int n = 0; n < 4; marks[m++] += n) {
    n++;
}
report("in a for update", marks[0] + " " + marks[1] + " " + marks[2] + " " + marks[3] + " m=" + m);
