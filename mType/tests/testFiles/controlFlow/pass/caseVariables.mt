// The cases of a switch share one scope: a variable declared in one is known
// in the others, which assign it before they read it.
interface Task { function run(): int; }
class A { public int v = 4; public constructor() {} }

function f(int x): int {
    switch (x) {
        case 1:
            int n = 1;
            return n;
        case 2:
            n = 20;
            return n + 1;
        case 3:
        case 4:
            if (x == 3) { n = 30; } else { n = 40; }
            n += 2;
            return n;
        case 5:
            n = 5;
        case 6:
            n = 6;
            Task t = () -> n * 2;
            return t.run();
        case 7: {
            int n = 70;
            return n;
        }
        default:
            int zero;
            return zero;
    }
    return -1;
}
for (int i = 1; i < 9; i++) { print(f(i)); }

function g(string s): string {
    switch (s) {
        case "a": string text = "one"; A a = new A(); return text + a.v;
        case "b": text = "two"; return text;
        case "c": a = new A(); return "" + a.v;
        default: text = "none"; break;
    }
    return "end";
}
print(g("a"));
print(g("b"));
print(g("c"));
print(g("d"));

// A variable without a type belongs to its case.
function h(int x): string {
    switch (x) {
        case 1: r = 1; return "int " + (r + 1);
        case 2: r = "two"; return r;
        case 3: r = 1.5; return "float " + r;
    }
    return "";
}
print(h(1));
print(h(2));
print(h(3));

// Around a loop, and at the top level.
int sum = 0;
for (int i = 0; i < 3000; i++) {
    switch (i % 3) {
        case 0: int part = 1; sum += part; break;
        case 1: part = 2; sum += part; break;
        default: part = 3; sum += part;
    }
}
print(sum);
