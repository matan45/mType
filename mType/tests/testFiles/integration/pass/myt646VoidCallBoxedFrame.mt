// MYT-646: void calls from boxed frames (string and object locals), and a
// void callee that throws through a compiled caller (the pending exception
// leaves before the call's result slot is pushed).
import * from "../../lib/exceptions/Exception.mt";

function logLabel(string s): void { }
function buildLabel(int n): string {
    string label = "";
    for (int i = 0; i < n; i = i + 1) {
        logLabel(label);
        if (i % 50 == 0) { label = label + "x"; }
    }
    return label;
}
string last = "";
for (int k = 0; k < 150; k = k + 1) { last = buildLabel(120); }
print("label=" + last);

class Counter {
    public int v;
    public constructor(int v) { this.v = v; }
}
function touchCounter(Counter c): void { c.v = c.v + 1; }
function bumpCounter(Counter c, int times): int {
    for (int i = 0; i < times; i = i + 1) { touchCounter(c); }
    return c.v;
}
Counter counter = new Counter(0);
int seen = 0;
for (int k = 0; k < 150; k = k + 1) { seen = bumpCounter(counter, 3); }
print("counter=" + seen);

class LimitException extends Exception {
    public constructor(string msg) : super(msg) {}
}
function checkLimit(int x): void {
    if (x == 400) { throw new LimitException("limit " + x); }
}
function step(int x): int {
    checkLimit(x);
    return 1;
}
int stepped = 0;
try {
    for (int i = 0; i < 1000; i = i + 1) { stepped = stepped + step(i); }
} catch (LimitException e) {
    print("caught " + e.getMessage() + " after " + stepped);
}

// Expected output:
// label=xxx
// counter=450
// caught limit 400 after 400
