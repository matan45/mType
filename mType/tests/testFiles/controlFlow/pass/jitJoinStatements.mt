import * from "../../lib/primitives/Int.mt";
// Statements whose branches join: match, switch, short-circuit combinations,
// null tests and safe navigation.
class Link {
    public int n; public Link? next;
    public constructor(int n, Link? next) { this.n = n; this.next = next; }
    public function big(): bool { return this.n > 4; }
}

function byMatch(int a, bool c): int {
    int r = 0;
    match (c ? a % 3 : 9) {
        case 0 -> { r = a > 4 ? 1 : 2; }
        case 1 -> { r = 3 + (c && a > 2 ? 10 : 20); }
        default -> { r = c ? 5 : 6; }
    }
    return r * 10 + (a > 4 ? 1 : 0);
}
function bySwitch(int a, bool c): int {
    int r = c ? 1 : 2;
    switch (a % 4) {
        case 0: r = r + (c ? 10 : 20);
        case 1: r = r * 3; break;
        case 2: return c ? -1 : -2;
        default: r = a > 4 ? r : 100;
    }
    return r;
}
function bySwitchText(int a, bool c): int {
    int r = 0;
    switch (c ? "x" : (a > 4 ? "y" : "z")) { case "x": r = 1; break; case "y": r = a > 6 ? 2 : 3; break; default: r = 4; }
    return r;
}
function logic(int a, bool c, bool d): bool { return (c && a > 3) || (d && (a < 2 || !c)) || (c ? d : a == 9); }
function logicOperand(int a, bool c, bool d): int { return 100 * ((c || d) && a > 2 ? 1 : 2) + ((c && d || a > 5) ? 3 : 4); }
function logicArgs(bool c, bool d, int a): int { return pick(c && d, c || a > 5, !(c ? d : a > 3)); }
function pick(bool x, bool y, bool z): int { return (x ? 1 : 0) + (y ? 2 : 0) + (z ? 4 : 0); }
function nullTests(Link? p, int a): int { return (p != null && p.n > a ? p.n : 0) + (p == null || p.next == null ? 10 : p.next.n * 100); }
function safeNavigation(Link? p, bool c): int { Link? q = c ? p?.next : p; return q == null ? -1 : q.n; }
function boolValue(Link p, bool c): string { return "" + (c ? p.big() : p.n == 3) + (p.big() || c); }

int[] sum = new int[8];
int letters = 0;
Link tail = new Link(3, null);
Link head = new Link(6, tail);
for (int i = 0; i < 800; i++) {
    int a = i % 11;
    bool c = i % 2 == 0;
    bool d = i % 3 == 0;
    Link? p = i % 5 == 0 ? null : (c ? head : tail);
    sum[0] = sum[0] + byMatch(a, c);
    sum[1] = sum[1] + bySwitch(a, c);
    sum[2] = sum[2] + bySwitchText(a, c);
    sum[3] = sum[3] + (logic(a, c, d) ? 1 : 0);
    sum[4] = sum[4] + logicOperand(a, c, d);
    sum[5] = sum[5] + logicArgs(c, d, a);
    sum[6] = sum[6] + nullTests(p, a);
    sum[7] = sum[7] + safeNavigation(p, d);
    letters = letters + strLength(boolValue(c ? head : tail, d));
}
for (int k = 0; k < 8; k++) { print(k + ": " + sum[k]); }
print(letters);
