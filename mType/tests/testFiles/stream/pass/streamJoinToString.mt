// MYT-577: joinToString(separator) joins the elements' toString(); "" on an
// empty stream.
import * from "../../lib/stream/Stream.mt";
import * from "../../lib/stream/Streams.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";

class Pt {
    int x;
    int y;
    constructor(int x, int y) { this.x = x; this.y = y; }
    public function toString(): string { return "(" + this.x + "," + this.y + ")"; }
}

Int[] nums = [new Int(1), new Int(2), new Int(3)];
print("[" + Streams::of<Int>(nums).joinToString(", ") + "]");
print("[" + Streams::of<Int>([new Int(9)]).joinToString(", ") + "]");
print("[" + Streams::empty<Int>().joinToString(", ") + "]");
Pt[] pts = [new Pt(1, 2), new Pt(3, 4)];
print(Streams::of<Pt>(pts).joinToString(" -> "));
String[] words = [new String("a"), new String("b")];
print(Streams::of<String>(words).map<String>(w -> new String(w.getValue() + w.getValue())).joinToString(""));

// Expected output:
// [1, 2, 3]
// [9]
// []
// (1,2) -> (3,4)
// aabb
