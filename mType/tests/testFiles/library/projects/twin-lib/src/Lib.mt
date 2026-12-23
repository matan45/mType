import * from "primitives/Int.mt";
import * from "primitives/String.mt";

// The main program and the library both compile this class; each program has
// its own constant pool, function table and code for it.
class Twin {
    public int n;
    public constructor(int n) { this.n = n; }
    public function weigh(string s): int { return this.n + s.length(); }
    public function size(int k): int {
        int r = 0;
        if (k > 2) { r = this.n + k; } else { r = this.weigh("lib") + k; }
        return r;
    }
    public function text(int k): string {
        string a = "x" + this.n;
        if (k == 1) { return a + "same"; }
        return a + "other";
    }
}

// Same name and signature as the main program's, another body.
class TwinHelper {
    public static function scale(int x): int {
        int r = x;
        if (x > 0) { r = r * 3; }
        return r;
    }
}

class LibShape {
    public constructor() { }
    public function area(int x): int { return x; }
}

class LibTwin {
    // The main program may override area: its code, then this program's again.
    public static function areas(LibShape s, int n): int {
        int t = 0;
        for (int i = 0; i < n; i++) { t = t + s.area(1) + TwinHelper::scale(1); }
        return t;
    }
    public static function helperLoop(int n): int {
        int t = 0;
        for (int i = 0; i < n; i++) { t = t + TwinHelper::scale(1); }
        return t;
    }
    public static function run(Twin d, int n): int {
        int t = 0;
        for (int i = 0; i < n; i++) { t = t + d.text(i % 2).length() + d.size(i % 4); }
        return t;
    }
    public static function twice(int x): int { return x * 2; }
    // Calls again after a call returned: the frame must still be the library's.
    public static function chain(int x): int {
        int a = LibTwin::twice(x);
        int b = LibTwin::twice(a) + LibTwin::twice(1);
        return a + b;
    }
    public static function chainLoop(int n): int {
        int t = 0;
        for (int i = 0; i < n; i++) { t = t + LibTwin::chain(i); }
        return t;
    }
    public static function depth(int n): int {
        if (n == 0) { return 0; }
        return 1 + LibTwin::depth(n - 1);
    }
}

function libStep(int x): int { return x * 3; }
function libTwoSteps(int x): int { return libStep(x) + libStep(x + 1); }
