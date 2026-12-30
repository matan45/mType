// The value of a store to a field of a value object may wait.
import { Int } from "../../lib/primitives/Int.mt";

value class V {
    public int x;
    public int y;
    public constructor(int x, int y) { this.x = x; this.y = y; }
}
function async four(): Promise<Int> { return new Int(4); }

V shared = new V(1, 1);
function async run(): Promise<void> {
    V v = new V(2, 2);
    v.x = (v.y = 5) + (await four());
    print(v.x + " " + v.y);
    v.x += (await four());
    print(v.x + " " + v.y);
    shared.x += (await four());
    shared.x += (shared.y = 3) + (await four());
    print(shared.x + " " + shared.y);
}
run();
print("end");
