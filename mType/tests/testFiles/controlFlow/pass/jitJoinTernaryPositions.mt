import * from "../../lib/primitives/Int.mt";
import * from "../../lib/exceptions/Exception.mt";
import * from "../../lib/exceptions/IllegalStateException.mt";
// Every shape joins two or more control-flow paths while values are on the
// operand stack. Each function runs often enough to be compiled; the sum of
// its results is the same in both tiers.
class Node {
    public int n;
    public string s;
    public int[] cells;
    public constructor(int n, string s) { this.n = n; this.s = s; this.cells = [n, n + 1, n + 2]; }
    public function get(): int { return this.n; }
    public function add(int a, int b): int { return this.n * 100 + a * 10 + b; }
}

function three(int a, int b, int c): int { return a * 10000 + b * 100 + c; }

function plain(int a, bool c): int { return c ? a : -a; }
function nested(int a, bool c): int { return c ? (a > 5 ? 1 : (a > 2 ? 2 : 3)) : (a > 7 ? 4 : 5); }
function nestedCondition(int a, bool c): int { return (c ? a > 5 : a < 3) ? 7 : 9; }
function operand(int a, bool c): int { return a * 1000 + (c ? 10 : 20) - (a > 4 ? 1 : 2); }
function leftOperand(int a, bool c): int { return (c ? a : 3) * (a > 4 ? 5 : 6) + 1; }
function argument(int a, bool c): int { return three(a, c ? 1 : 2, a > 4 ? 3 : (c ? 4 : 5)); }
function index(int a, bool c): int { int[] xs = [a, 20, 30]; return xs[c ? 0 : (a > 4 ? 1 : 2)]; }
function storeIndex(int a, bool c): int { int[] xs = [0, 0, 0]; xs[c ? 0 : 2] = a > 4 ? a : 50; return xs[0] * 100 + xs[2]; }
function arrayReceiver(int a, bool c, int[] xs, int[] ys): int { return (c ? xs : ys)[a % 2] + (c ? ys : xs).length; }
function receiver(int a, bool c, Node p, Node q): int { return (c ? p : q).get() * 1000 + (a > 4 ? q : p).n; }
function receiverAndArgs(int a, bool c, Node p, Node q): int { return (c ? p : q).add(a > 4 ? 1 : 2, c ? 3 : 4); }
function condition(int a, bool c): int { int r = 0; if (c ? a > 4 : a > 8) { r = 1; } while (r < (c ? 3 : 6)) { r = r + 2; } return r; }
function textPart(int a, bool c): string { return "a" + (c ? "yes" : "n") + a + (a > 4 ? "" : "low") + (c ? a : 7); }
function interpolated(int a, bool c): string { return $"{c ? a : 0}-{a > 4 ? "big" : "small"}"; }
function early(int a, bool c): int { if (c) { return a > 4 ? 1 : 2; } return a > 4 ? 3 : 4; }
function locals(int a, bool c): int { int x = c ? a : 1; int y = x > 4 ? x : 2; x = y > a ? y : a; return x * 100 + y; }

function runAll(): void {
    Node p = new Node(3, "p");
    Node q = new Node(8, "q");
    int[] xs = [1, 2, 3];
    int[] ys = [40, 50];
    int[] sum = new int[15];
    string text = "";
    int textLength = 0;
    for (int i = 0; i < 600; i++) {
        int a = i % 11;
        bool c = i % 3 == 0;
        sum[0] = sum[0] + plain(a, c);
        sum[1] = sum[1] + nested(a, c);
        sum[2] = sum[2] + nestedCondition(a, c);
        sum[3] = sum[3] + operand(a, c);
        sum[4] = sum[4] + leftOperand(a, c);
        sum[5] = sum[5] + argument(a, c);
        sum[6] = sum[6] + index(a, c);
        sum[7] = sum[7] + storeIndex(a, c);
        sum[8] = sum[8] + arrayReceiver(a, c, xs, ys);
        sum[9] = sum[9] + receiver(a, c, p, q);
        sum[10] = sum[10] + receiverAndArgs(a, c, p, q);
        sum[11] = sum[11] + condition(a, c);
        sum[12] = sum[12] + early(a, c);
        sum[13] = sum[13] + locals(a, c);
        text = textPart(a, c) + "|" + interpolated(a, c);
        textLength = textLength + strLength(text);
    }
    for (int k = 0; k < 14; k++) { print(k + ": " + sum[k]); }
    print(text + " " + textLength);
}

runAll();
