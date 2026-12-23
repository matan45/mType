import * from "../../lib/primitives/Int.mt";
// Hot loops: the loop is entered from the interpreter (OSR) before a join, or
// with a join inside its body, its condition, or a nested loop.
class Cell { public int v; public constructor(int v) { this.v = v; } }

function joinBeforeLoop(int seed): int {
    int start = seed > 3 ? 5 : 7;
    float scale = seed > 3 ? seed : 0.5;
    int acc = 0;
    for (int i = seed > 3 ? 0 : 1; i < 3000; i++) { acc = (acc * 3 + start + i) % 10007; }
    return acc + (scale > 1.0 ? 1 : 2);
}
function joinInBody(int n): int {
    int acc = 1;
    for (int i = 0; i < n; i++) { acc = (acc * 31 + (i % 3 == 0 ? i : (i % 5 == 0 ? 2 : -i)) + 100000) % 9973; }
    return acc;
}
function joinInCondition(int n): int {
    int acc = 0;
    int i = 0;
    while (i % 2 == 0 ? i < n : i < n + 5) { acc = acc + (i % 7 == 3 ? 10 : 1); i++; }
    return acc * 10000 + i;
}
function nestedLoops(int n): int {
    int acc = 0;
    for (int i = 0; i < n; i++) {
        for (int j = 0; j < (i % 2 == 0 ? 3 : 5); j++) {
            if (j == (i % 4 == 1 ? 2 : 4)) { continue; }
            acc = acc + (j > 1 ? i : (i % 3 == 0 ? j : 7));
            if (acc > (i % 2 == 0 ? 900000 : 800000)) { break; }
        }
    }
    return acc;
}
function objectsInLoop(int n): int {
    Cell a = new Cell(1);
    Cell b = new Cell(2);
    Cell? last = null;
    int acc = 0;
    for (int i = 0; i < n; i++) {
        Cell x = i % 3 == 0 ? a : b;
        x.v = (x.v + (i % 2 == 0 ? 1 : 2)) % 1000;
        last = i % 4 == 0 ? null : x;
        acc = (acc + (last == null ? 5 : last.v)) % 100003;
    }
    return acc;
}
function textInLoop(int n): int {
    int acc = 0;
    for (int i = 0; i < n; i++) {
        string s = i % 2 == 0 ? "even" : "odd" + i;
        acc = acc + strLength("<" + (i % 5 == 0 ? "five" : s) + ">");
    }
    return acc;
}
function floatsInLoop(int n): float {
    float acc = 0.0;
    for (int i = 0; i < n; i++) { acc = acc * 0.5 + (i % 2 == 0 ? i : 0.25); }
    return acc;
}

print(joinBeforeLoop(2)); print(joinBeforeLoop(9));
print(joinInBody(5000)); print(joinInCondition(4000)); print(nestedLoops(3000));
print(objectsInLoop(5000)); print(textInLoop(3000)); print(floatsInLoop(4001));

int top = 0;
for (int i = 0; i < 4000; i++) { top = (top * 7 + (i % 3 == 1 ? i : (i > 2000 ? 3 : 4))) % 10007; }
print(top);
