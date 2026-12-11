// MYT-586: a reversed comparator gives a max-heap; Comparators::reverseOrder
// and Comparators::reversed both work, and top-3 selection is a loop of
// dequeue.
import * from "../../lib/collections/PriorityQueue.mt";
import * from "../../lib/functional/Comparators.mt";
import * from "../../lib/primitives/Int.mt";

PriorityQueue<Int> maxHeap = new PriorityQueue<Int>(Comparators::reverseOrder<Int>());
int[] scores = [55, 91, 12, 78, 91, 33, 64];
for (int s : scores) { maxHeap.enqueue(s); }
string top = "";
for (int i = 0; i < 3; i = i + 1) { top = top + maxHeap.dequeue() + " "; }
print("top 3: " + top);

PriorityQueue<Int> viaReversed = new PriorityQueue<Int>(Comparators::reversed<Int>((a, b) -> a.getValue() - b.getValue()));
for (int s : scores) { viaReversed.add(s); }
print("reversed(asc) front: " + viaReversed.peek());

// Expected output:
// top 3: 91 91 78
// reversed(asc) front: 91
