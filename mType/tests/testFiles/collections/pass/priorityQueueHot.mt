// MYT-586 hot variant: a scheduler loop. 3000 rounds each enqueue two
// pseudo-random priorities and dequeue the smallest, through a Queue<Int>
// receiver, so siftUp/siftDown and the comparator call are compiled.
import * from "../../lib/collections/PriorityQueue.mt";
import * from "../../lib/interfaces/Queue.mt";
import * from "../../lib/primitives/Int.mt";

Queue<Int> q = new PriorityQueue<Int>((a, b) -> a.getValue() - b.getValue());
int state = 7;
int checksum = 0;
for (int i = 0; i < 3000; i = i + 1) {
    state = (state * 75 + 74) % 65537;
    q.enqueue(state % 1000);
    state = (state * 75 + 74) % 65537;
    q.enqueue(state % 1000);
    checksum = checksum + q.dequeue().getValue() * (i % 7 + 1);
}
print("size " + q.size() + " front " + q.peek() + " checksum " + checksum);

// Expected output:
// size 3000 front 421 checksum 2882260
