// MYT-743: a function that calls itself runs in frames of its own code; each
// is a line of the trace.
import * from "../../lib/exceptions/Exception.mt";
import * from "../../lib/exceptions/IndexOutOfBoundsException.mt";

int[] cells = new int[4];

function sumTo(int n, int at): int {
    if (n == 0) { return cells[at]; }
    return n + sumTo(n - 1, at);
}
function tree(int n, int at): int {
    if (n < 2) { return cells[at]; }
    int left = tree(n - 2, 1);
    return left + tree(n - 1, at) * 2;
}
function isEven(int n, int at): int { if (n == 0) { return cells[at]; } int r = isOdd(n - 1, at); return r; }
function isOdd(int n, int at): int { if (n == 0) { return 0; } int r = isEven(n - 1, at); return r; }

function digits(string text, int n, int at): string {
    if (n == 0 && at > 3) { throw new Exception("digits of " + text); }
    if (n == 0) { return text; }
    string rest = digits(text + n, n - 1, at);
    return rest + ".";
}
class Walker {
    public constructor() {}
    public function walk(int depth, int at): int {
        if (depth == 0) { return cells[at]; }
        int below = this.walk(depth - 1, at);
        return below + 1;
    }
    public static function down(int depth, int at): int {
        if (depth == 0) { return cells[at]; }
        int below = Walker::down(depth - 1, at);
        return below + 1;
    }
}

function run(int kind, int at): string {
    if (kind == 0) { return "" + sumTo(4, at); }
    if (kind == 1) { return "" + tree(5, at); }
    if (kind == 2) { return "" + isEven(4, at); }
    if (kind == 3) { return "" + new Walker().walk(3, at); }
    if (kind == 4) { return "" + Walker::down(3, at); }
    if (kind == 5) { return digits("", 3, at); }
    return "";
}

for (int kind = 0; kind < 6; kind++) {
    for (int n = 0; n < 6; n++) {
        try {
            print(run(kind, n < 5 ? 1 : 9));
        } catch (Exception e) {
            print(e.getMessage());
            print(e.getStackTrace());
        }
    }
}
