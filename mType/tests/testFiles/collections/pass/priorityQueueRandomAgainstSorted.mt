// MYT-586 AC5: 1000 pseudo-random values (a seeded linear congruential
// generator: lib/math/Random.mt has no seed) go into a PriorityQueue; the
// dequeue order must equal the same values sorted with List.sort. Then the
// queue is refilled, 300 values are removed by value (remove(item) restores
// the heap from the middle) and the rest must still come out sorted.
import * from "../../lib/collections/PriorityQueue.mt";
import * from "../../lib/collections/ArrayList.mt";
import * from "../../lib/primitives/Int.mt";

class Lcg {
    int state;
    constructor(int seed) { this.state = seed; }
    public function next(): int {
        this.state = (this.state * 1103515245 + 12345) % 2147483648;
        return this.state % 10000;
    }
}

Lcg random = new Lcg(12345);
PriorityQueue<Int> pq = PriorityQueue::natural<Int>();
ArrayList<Int> all = new ArrayList<Int>();
for (int i = 0; i < 1000; i = i + 1) {
    int v = random.next();
    pq.enqueue(v);
    all.add(v);
}
all.sort((a, b) -> a.getValue() - b.getValue());
bool same = true;
for (int i = 0; i < 1000; i = i + 1) {
    if (pq.dequeue().getValue() != all.get(i).getValue()) { same = false; }
}
print("1000 values dequeue in sorted order: " + same + ", empty after: " + pq.isEmpty());

for (int i = 0; i < 1000; i = i + 1) { pq.enqueue(all.get(i)); }
int removed = 0;
for (int i = 0; i < 1000; i = i + 3) {
    if (pq.remove(all.get(i))) { removed = removed + 1; }
}
int last = -1;
bool ordered = true;
int n = 0;
while (!pq.isEmpty()) {
    int v = pq.dequeue().getValue();
    if (v < last) { ordered = false; }
    last = v;
    n = n + 1;
}
print("removed " + removed + ", " + n + " left, still in order: " + ordered);

// Expected output:
// 1000 values dequeue in sorted order: true, empty after: true
// removed 334, 666 left, still in order: true
