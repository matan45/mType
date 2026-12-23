import * from "primitives/Int.mt";
import * from "primitives/String.mt";

// In a file of one name on both sides: one declaration, which a program and a
// library may both have (MYT-718).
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
