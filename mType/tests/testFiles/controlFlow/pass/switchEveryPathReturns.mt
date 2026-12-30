// A case without a break runs into the next one. When the last case returns and
// no break leaves the switch, every path returns: labels in a group and a case
// that falls into the next were refused.
import * from "../../lib/exceptions/Exception.mt";
function grouped(int n): string {
    switch (n) {
        case 1:
        case 2: return "low";
        case 3: { return "three"; }
        default: return "high";
    }
}
function falling(int n): string {
    string seen = "";
    switch (n) {
        case 1: seen += "one ";
        case 2: seen += "two ";
        default: return seen + "end";
    }
}
function defaultFirst(int n): string {
    switch (n) {
        default: n = 7;
        case 1: return "ran " + n;
    }
}
function afterReturn(int n): string {
    switch (n) {
        case 1: return "one"; break;
        case 2: { if (n > 1) { return "two"; } else { throw new Exception("never"); } break; }
        default: return "other"; break;
    }
}
function ownBreaks(int n): string {
    switch (n) {
        case 1: while (true) { break; }
        case 2: switch (n) { case 1: break; default: n = 20; }
        default: return "got " + n;
    }
}
function endless(int n): int {
    switch (n) {
        case 1:
        case 2: return n;
        default: while (true) { n = n + 1; if (n > 9) { return n; } }
    }
}
class Lamp {
    public int level = 2;
    public constructor() { }
    public function name(): string {
        switch (this.level) {
            case 1:
            case 2: return "dim";
            default: return "bright";
        }
    }
}

int calls = 0;
for (int i = 0; i < 1500; i++) {
    if (grouped(i % 4) != "") { calls++; }
    if (falling(i % 4) != "") { calls++; }
}
print(calls);
print(grouped(1) + " " + grouped(2) + " " + grouped(3) + " " + grouped(4));
print(falling(1) + ", " + falling(2) + ", " + falling(3));
print(defaultFirst(1) + ", " + defaultFirst(5));
print(afterReturn(1) + " " + afterReturn(2) + " " + afterReturn(3));
print(ownBreaks(1) + ", " + ownBreaks(2) + ", " + ownBreaks(3));
print(endless(2) + " " + endless(5));
print(new Lamp().name());

// Expected output:
// 3000
// low low three high
// one two end, two end, end
// ran 1, ran 7
// one two other
// got 1, got 20, got 3
// 2 10
// dim
