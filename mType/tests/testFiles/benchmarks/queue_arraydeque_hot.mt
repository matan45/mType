// MYT-584 AC7: FIFO queue throughput of ArrayDeque through a Queue<Int>-typed
// receiver. One of three benchmarks with the same workload
// (queue_arraydeque_hot, queue_arrayqueue_hot, queue_linkedlist_hot) so the
// three queue implementations compare directly; medians are recorded in
// docs/bench-baseline.md. TARGET: ~0.5-2s JIT-on.
// Path: interface dispatch Queue<Int>.enqueue/dequeue/size on a steady-state
// queue of 32 elements, so ring buffers wrap around continuously; one Int is
// allocated per enqueue.

import * from "../lib/collections/ArrayDeque.mt";
import * from "../lib/interfaces/Queue.mt";
import * from "../lib/primitives/Int.mt";

function churn(Queue<Int> q, int rounds): int {
    for (int i = 0; i < 32; i = i + 1) {
        q.enqueue(i);
    }
    int sum = 0;
    for (int r = 0; r < rounds; r = r + 1) {
        q.enqueue(r);
        q.enqueue(r + 1);
        sum = sum + q.dequeue().getValue();
        sum = sum + q.dequeue().getValue() + q.size();
    }
    while (q.size() > 0) {
        sum = sum + q.dequeue().getValue();
    }
    return sum;
}

int N = 200000;
print("queue_arraydeque_hot sum=" + churn(new ArrayDeque<Int>(), N));
