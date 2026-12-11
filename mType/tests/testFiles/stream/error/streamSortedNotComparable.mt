// Error (MYT-576): Stream.sorted() on elements that do not implement Comparable
// throws ClassCastException naming the element (the default toString() is
// "ClassName@hash"). Replaces streamSortedThrows.
import * from "../../lib/stream/Stream.mt";
import * from "../../lib/stream/Streams.mt";

class Plain {
    public int v;
    constructor(int v) { this.v = v; }
}

Plain[] items = [new Plain(2), new Plain(1)];
Streams::of<Plain>(items).sorted().toArray();
print("should not reach");
