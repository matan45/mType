// MYT-747: an argument that sets the receiver to null: the call sees it.
import { Exception } from "../../lib/exceptions/Exception.mt";
value class V {
    public int x;
    public int y;
    public constructor(int x, int y) { this.x = x; this.y = y; }
    public function bump(int n): int { this.x = this.x + n; return this.x * 100 + this.y; }
    public function sum(int n): int { return this.x * 100 + this.y; }
    public function toS(): string { return "(" + this.x + "," + this.y + ")"; }
}

class H {
    public V? v = new V(1, 0);
    public constructor() { }
    public function clear(): int { this.v = null; return 1; }
}
function f(H h): string {
    if (h.v != null) {
        try { return "" + h.v.sum(h.clear()); } catch (Exception e) { return "caught"; }
    }
    return "null";
}
for (int i = 0; i < 200; i++) { string s = f(new H()); if (i == 199) { print(s); } }
