// MYT-584 hot variant: 2000 rounds of mixed front/rear traffic on one deque,
// through the class and a Deque<T> receiver, so the inline caches and the JIT
// see every end operation, wrap-around and growth.
import * from "../../lib/collections/ArrayDeque.mt";
import * from "../../lib/interfaces/Deque.mt";
import * from "../../lib/primitives/Int.mt";

ArrayDeque<Int> d = new ArrayDeque<Int>();
Deque<Int> view = d;
int checksum = 0;
for (int i = 0; i < 2000; i = i + 1) {
    d.addLast(i);
    view.addFirst(i * 2);
    if (i % 3 == 0) { checksum = checksum + d.removeFirst().getValue(); }
    if (i % 5 == 0) { checksum = checksum + view.removeLast().getValue(); }
    if (i % 7 == 0) { view.push(i); checksum = checksum + d.pop().getValue(); }
}
print("size " + d.size() + " checksum " + checksum + " first " + d.peekFirst() + " last " + view.peekLast());

// Expected output:
// size 2933 checksum 2016951 first 3998 last 1999
