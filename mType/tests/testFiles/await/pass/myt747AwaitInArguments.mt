// MYT-747: an argument that awaits: the receiver is read after it.
import { Int } from "../../lib/primitives/Int.mt";
value class V {
    public int x;
    public int y;
    public constructor(int x, int y) { this.x = x; this.y = y; }
    public function bump(int n): int { this.x = this.x + n; return this.x * 100 + this.y; }
    public function sum(int n): int { return this.x * 100 + this.y; }
    public function toS(): string { return "(" + this.x + "," + this.y + ")"; }
}

function async late(int n): Promise<Int> { return n; }
function async f(): Promise<Int> {
    V v = new V(1, 0);
    v.bump(await late(4));
    v.bump(v.y = await late(5));
    print(v.toS());
    return v.x;
}
print(await f());
