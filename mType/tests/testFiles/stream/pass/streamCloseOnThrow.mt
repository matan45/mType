// MYT-572: every terminal operation closes its source in a finally block, so
// the source is closed exactly once also when a lambda throws, and when a
// short-circuiting terminal returns early.
import * from "../../lib/stream/Stream.mt";
import * from "../../lib/stream/Streams.mt";
import * from "../../lib/Iterator.mt";
import * from "../../lib/Iterable.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/exceptions/RuntimeException.mt";

class CountingIterator implements Iterator<Int> {
    private int next;
    private int end;
    private Source owner;
    constructor(int end, Source owner) { this.next = 1; this.end = end; this.owner = owner; }
    public function hasNext(): bool { return this.next <= this.end; }
    public function next(): Int {
        Int v = new Int(this.next);
        this.next = this.next + 1;
        return v;
    }
    public function close(): void { this.owner.closes = this.owner.closes + 1; }
}

class Source implements Iterable<Int> {
    public int closes;
    constructor() { this.closes = 0; }
    public function iterator(): Iterator<Int> { return new CountingIterator(5, this); }
    public function toArray(): Int[] { Int[] none = new Int[0]; return none; }
}

Source src = new Source();

try {
    Streams::fromIterable<Int>(src).forEach(x -> {
        if (x.getValue() == 2) {
            throw new RuntimeException("boom in forEach");
        }
    });
} catch (RuntimeException e) {
    print("forEach: " + e.getMessage() + ", closes " + src.closes);
}

try {
    int n = Streams::fromIterable<Int>(src).filter(x -> {
        throw new RuntimeException("boom in filter");
        return true;
    }).count();
    print("count: no exception " + n);
} catch (RuntimeException e) {
    print("count: " + e.getMessage() + ", closes " + src.closes);
}

try {
    Int[] arr = Streams::fromIterable<Int>(src).map<Int>(x -> {
        if (x.getValue() == 4) {
            throw new RuntimeException("boom in map");
        }
        return x;
    }).toArray();
    print("toArray: no exception " + arr.length);
} catch (RuntimeException e) {
    print("toArray: " + e.getMessage() + ", closes " + src.closes);
}

bool any = Streams::fromIterable<Int>(src).anyMatch(x -> x.getValue() == 1);
print("anyMatch: " + any + ", closes " + src.closes);
int all = Streams::fromIterable<Int>(src).count();
print("count: " + all + ", closes " + src.closes);

// Expected output:
// forEach: boom in forEach, closes 1
// count: boom in filter, closes 2
// toArray: boom in map, closes 3
// anyMatch: true, closes 4
// count: 5, closes 5
