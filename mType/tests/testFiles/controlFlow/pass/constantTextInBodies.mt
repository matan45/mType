// MYT-754: neighbouring literals of a text were joined at compile time only in
// some bodies, not in those of switch, match, a constructor or a lambda. The
// text must be the one that the same values make at run time.
class Label {
    public string text;
    public constructor(int kind) { this.text = "a" + "b" + 1 + kind + 2.0 + true; }
    @Override
    public function toString(): string { return this.text; }
}

interface Texts { function of(int k): string; }

function inSwitch(int k): string {
    switch (k) {
        case 0: return "a" + "b" + 1;
        case 1: return "f" + 1.0 + 0.1 + 100000000000000000000.0 + 0.0000001;
        case 2: return "n" + 1 + 2 + k + 3 + 4;
        case 3: return 1 + 2 + "x" + true + false;
        default: return "" + "";
    }
}

function inMatch(int k): string {
    match (k) {
        case 0 -> { return "m" + 0 + true + k; }
        case 1 -> { return "one" + "!"; }
        default -> { return k + "" + "d" + 1.5; }
    }
}

function atRunTime(int k, string a, string b, int one, float point, float tenth, float big, float small, bool yes, bool no): string {
    switch (k) {
        case 0: return a + b + one;
        case 1: return "f" + point + tenth + big + small;
        case 2: { int two = one + one; int three = two + one; int four = three + one; return "n" + one + two + k + three + four; }
        case 3: { int three = one + one + one; return three + "x" + yes + no; }
        default: return "";
    }
}

function nullText(Label? label): string { return "" + label; }
function nullInside(Label? label): string { return "" + "<" + label + ">" + 1; }
function holes(int a, float b): string { return $"{a}{b}"; }
function onlyHole(bool a): string { return $"{a}"; }

Texts lambda = (k) -> { return "l" + 1 + "a" + 2.5 + k + "m" + "n"; };
string all = "";
int equal = 0;
for (int i = 0; i < 2000; i++) {
    int k = i % 5;
    string text = inSwitch(k);
    if (text == atRunTime(k, "a", "b", 1, 1.0, 0.1, 100000000000000000000.0, 0.0000001, true, false)) { equal = equal + 1; }
    string one = "[" + text + "|" + inMatch(i % 3) + "|" + lambda.of(k) + "|" + new Label(k) + "|" + nullText(null) + "|"
        + nullInside(null) + "|" + nullInside(new Label(k)) + "|" + holes(k, 2.0) + "|" + onlyHole(k == 0) + "]";
    if (i < 5) { print(one); }
    if (i % 400 == 0) { all = all + one; }
}
print(equal);
print(all);
