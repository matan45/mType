// MYT-573 (GC fix): live nodes of a doubly linked list survive cycle
// collections while the list is built and iterated. A Value holds an object
// through a bridge that owns one shared_ptr, so `a.next` and `b.prev` copied
// from one local count once in the object's use_count. The cycle collector
// subtracted once per Value, drove live nodes to zero and cleared their fields:
// sums came out wrong or failed with "Invalid binary operation" after a few
// hundred rounds (the first collection). Dead lists must still be collected.
class Nd {
    public int data;
    public Nd? next;
    public Nd? prev;
    constructor(int d) { this.data = d; this.next = null; this.prev = null; }
}

class Lst {
    Nd? head;
    Nd? tail;
    constructor() { this.head = null; this.tail = null; }
    public function add(int d): void {
        Nd n = new Nd(d);
        if (this.head == null) {
            this.head = n;
            this.tail = n;
        } else {
            Nd? last = this.tail;
            if (last != null) {
                n.prev = last;
                last.next = n;
            }
            this.tail = n;
        }
    }
    public function iter(): It { return new It(this.head); }
}

class It {
    Nd? cur;
    constructor(Nd? h) { this.cur = h; }
    public function hasNext(): bool { return this.cur != null; }
    public function next(): int {
        Nd? n = this.cur;
        if (n == null) { return -1000000; }
        this.cur = n.next;
        return n.data;
    }
}

function sumIt(Lst l): int {
    int s = 0;
    It it = l.iter();
    while (it.hasNext()) {
        s = s + it.next();
    }
    return s;
}

int bad = 0;
for (int round = 0; round < 3000; round++) {
    Lst l = new Lst();
    for (int k = 1; k <= 4; k++) {
        l.add(round * 10 + k);
    }
    if (sumIt(l) != round * 40 + 10) {
        bad = bad + 1;
    }
}
print("rounds with a wrong sum: " + bad);

// Expected output:
// rounds with a wrong sum: 0
