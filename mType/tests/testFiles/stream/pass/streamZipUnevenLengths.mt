// MYT-579: zip ends with the shorter stream, on either side, and closes both
// sources.
import * from "../../lib/stream/Stream.mt";
import * from "../../lib/stream/Streams.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/Iterator.mt";
import * from "../../lib/Iterable.mt";

class Counted implements Iterator<Int> {
    int next;
    int end;
    Log log;
    constructor(int end, Log log) { this.next = 0; this.end = end; this.log = log; }
    public function hasNext(): bool { return this.next < this.end; }
    public function next(): Int { this.next = this.next + 1; return new Int(this.next); }
    public function close(): void { this.log.closes = this.log.closes + 1; }
}
class Source implements Iterable<Int> {
    int size;
    Log log;
    constructor(int size, Log log) { this.size = size; this.log = log; }
    public function iterator(): Iterator<Int> { return new Counted(this.size, this.log); }
    public function toArray(): Int[] { Int[] none = new Int[0]; return none; }
}
class Log {
    public int closes;
    constructor() { this.closes = 0; }
}

Log log = new Log();
int shortLeft = Streams::fromIterable<Int>(new Source(2, log)).zip<Int, Int>(Streams::fromIterable<Int>(new Source(5, log)), (x, y) -> x).count();
int shortRight = Streams::fromIterable<Int>(new Source(5, log)).zip<Int, Int>(Streams::fromIterable<Int>(new Source(3, log)), (x, y) -> y).count();
print("pairs " + shortLeft + " " + shortRight + ", sources closed " + log.closes);
print("with empty: " + Streams::range(0, 4).zip<Int, Int>(Streams::empty<Int>(), (x, y) -> x).count());

// Expected output:
// pairs 2 3, sources closed 4
// with empty: 0
