// An object that stays in its function is an operand like any other: `+` joins
// its text, whatever stands on the other side, and in either tier.
import * from "../../lib/exceptions/Exception.mt";

class Point {
    public int x;
    public constructor(int x) { this.x = x; }
    @Override
    public function toString(): string { return "P" + this.x; }
}

class Plain {
    public int x = 7;
    public constructor() {}
}

// toString() may keep the object it is called on.
class Remembered {
    public static Remembered? last = null;
    public int x;
    public constructor(int x) { this.x = x; }
    @Override
    public function toString(): string {
        Remembered::last = this;
        return "R" + this.x;
    }
}

// The object is an operand, and an element, while it is made.
class Labelled {
    public int x;
    public string label;
    public constructor(int x) {
        this.x = x;
        this.label = this + 1 + "/" + (2 + this);
        Labelled[] both = [this, this];
        both[1].x = both[0].x + 1;
        this.label += "/" + both[0].x;
    }
    @Override
    public function toString(): string { return "L" + this.x; }
}

function beside(int n): string {
    Point p = new Point(n);
    string whole = p + 1;
    string left = 1 + p;
    string fraction = "" + (p + 1.5);
    string flag = true + p;
    string two = p + p;
    string none = p + null;
    p.x = n + 1;
    Point same = p;
    string later = same + n;
    return whole + " " + left + " " + fraction + " " + flag + " " + two + " " + none + " " + later;
}

function plain(): string {
    Plain p = new Plain();
    string s = p + 1;
    s += p;
    return s;
}

function interpolated(int n): string {
    Point p = new Point(n);
    Point q = new Point(n + 1);
    string s = $"{p}{q}";
    return s;
}

function remember(int n): int {
    Remembered r = new Remembered(n);
    string s = r + n;
    return s == "R" + n + n ? r.x : -1;
}

function labelled(int n): string {
    Labelled l = new Labelled(n);
    string s = l.label;
    return s;
}

print(beside(3));
print(plain());
print(interpolated(4));
print(remember(5));
print(labelled(6));

int sum = 0;
int kept = 0;
int labels = 0;
for (int i = 0; i < 1200; i++) {
    if (beside(i % 10) == $"P{i % 10}1 1P{i % 10} P{i % 10}1.5 trueP{i % 10} P{i % 10}P{i % 10} P{i % 10}null P{i % 10 + 1}{i % 10}") { sum++; }
    int x = remember(i);
    Remembered? last = Remembered::last;
    if (last != null && last.x == i && x == i) { kept++; }
    if (labelled(i % 10) == $"L{i % 10}1/2L{i % 10}/{i % 10 + 1}") { labels++; }
}
print(sum);
print(kept);
print(labels);
