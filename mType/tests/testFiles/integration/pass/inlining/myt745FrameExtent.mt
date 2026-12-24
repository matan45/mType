import * from "../../../lib/exceptions/Exception.mt";
// MYT-745: a compiled frame has the slots its code uses, no more.
// Frames whose operand depth and inlined locals differ from call to call.
class Cell {
    public string label;
    public int n;
    public constructor(string label, int n) { this.label = label; this.n = n; }
    public function sum(int a, int b, int c): int {
        int p1 = a + 1; int p2 = b + 2; int p3 = c + 3; int p4 = p1 * p2; int p5 = p4 + p3;
        string t = "s" + p5;
        string u = t + ":" + this.label;
        if (u == "never") { return 0 - 1; }
        return p5 + this.n;
    }
    public function tag(string x): string { return x + this.label; }
    public function risky(int i): string {
        string held = "held" + i;
        if (i % 7 == 0) { throw new Exception("at " + held); }
        return held;
    }
}
class Wide extends Cell {
    public constructor(string label, int n) : super(label, n) {}
    @Override
    public function sum(int a, int b, int c): int {
        string s1 = "a" + a; string s2 = "b" + b; string s3 = "c" + c; string s4 = s1 + s2; string s5 = s4 + s3;
        string s6 = s5 + s1; string s7 = s6 + s2;
        if (s7 == "x") { return 0; }
        return a + b + c + this.n;
    }
}
function deep(Cell c, int i): string {
    return c.tag("1" + c.tag("2" + c.tag("3" + c.tag("4" + c.tag("5" + c.tag("6" + c.tag("7" + c.tag("8" + i))))))));
}
function pick(Cell c, int i): int {
    return i % 2 == 0 ? c.sum(i, c.sum(1, 2, c.sum(i, i, i)), 3) : (i % 3 == 0 && c.sum(1, 1, 1) > 0 ? 7 : i);
}
function guarded(Cell c, int i): string {
    try {
        return "<" + ("(" + ("[" + c.risky(i)));
    } catch (Exception e) {
        return e.getMessage();
    }
}
function firstOver(Cell[] cells, int limit): string {
    for (int i = 0; i < 100000; i++) {
        Cell c = cells[i % 2];
        string s = c.tag("k" + i);
        if (c.sum(i, i, 1) > limit) { return "x" + ("y" + (s + i)); }
    }
    return "none";
}
Cell plain = new Cell("p", 5);
Cell wide = new Wide("w", 9);
Cell[] cells = [plain, wide];
int total = 0;
int chars = 0;
int caught = 0;
for (int i = 0; i < 4000; i++) {
    Cell c = cells[i % 2];
    total = total + c.sum(i, i + 1, i + 2) % 1000 + pick(c, i) % 100;
    if (deep(c, i) != "") { chars = chars + 1; }
    string g = guarded(c, i);
    if (g == "at held" + i) { caught = caught + 1; }
}
print(total);
print(chars);
print(caught);
print(deep(wide, 42));
print(firstOver(cells, 9000));
print(guarded(plain, 14) + " " + guarded(wide, 15));
