// MYT-579: distinct compares with equals and hashCode (it used ==, which is
// identity for reference classes, so equal user objects were all kept), keeps
// first occurrences in order, and runs in linear time.
import * from "../../lib/stream/Stream.mt";
import * from "../../lib/stream/Streams.mt";
import * from "../../lib/primitives/Int.mt";

class Pt {
    int x;
    int y;
    constructor(int x, int y) { this.x = x; this.y = y; }
    public function equals(Pt other): bool { return this.x == other.x && this.y == other.y; }
    public function hashCode(): int { return this.x * 31 + this.y; }
    public function toString(): string { return "(" + this.x + "," + this.y + ")"; }
}

Pt[] pts = [new Pt(1, 2), new Pt(3, 4), new Pt(1, 2), new Pt(5, 6), new Pt(3, 4)];
print("points: " + Streams::of<Pt>(pts).distinct().joinToString(" "));
Int[] nums = [new Int(3), new Int(1), new Int(3), new Int(2), new Int(1)];
print("ints: " + Streams::of<Int>(nums).distinct().joinToString(" "));
print("many: " + Streams::range(0, 3000).map<Int>(x -> new Int(x.getValue() % 7)).distinct().count());

// Expected output:
// points: (1,2) (3,4) (5,6)
// ints: 3 1 2
// many: 7
