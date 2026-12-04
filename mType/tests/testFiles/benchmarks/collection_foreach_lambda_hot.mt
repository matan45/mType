// MYT-568: baseline for a collection forEach(Consumer lambda) before the
// MYT-573 base-class refactor. TARGET: ~0.3-1s JIT-on.
// Path: ArrayList.stream() -> StreamImpl.forEach (StreamImpl.mt:116) ->
// ListIterator hasNext/next -> Consumer.accept on a lambda that writes into a
// captured object. No collection has forEach(Consumer) yet (it arrives with
// MYT-574), so the stream terminal is the only built-in forEach today; when
// MYT-574 lands, switch to xs.forEach(action) and capture a new baseline.
// Inner sequence: M = 1000 elements per forEach. MYT-254 (docs/limitations.md)
// needs an iterator whose hasNext() runs its own loop; ListIterator has none,
// so the size is not capped by it.

import * from "../lib/collections/ArrayList.mt";
import * from "../lib/stream/Stream.mt";
import * from "../lib/functional/Consumer.mt";
import * from "../lib/primitives/Int.mt";

class Acc {
    int sum;
    int seen;

    constructor() {
        this.sum = 0;
        this.seen = 0;
    }

    public function accumulate(int v): void {
        this.sum = this.sum + v;
        this.seen = this.seen + 1;
    }

    public function getSum(): int {
        return this.sum;
    }

    public function getSeen(): int {
        return this.seen;
    }
}

function runForEach(ArrayList<Int> xs, Consumer<Int> action): void {
    xs.stream().forEach(action);
}

int M = 1000;
ArrayList<Int> data = new ArrayList<Int>();
for (int i = 0; i < M; i = i + 1) {
    data.add(new Int(i));
}

Acc acc = new Acc();
Consumer<Int> action = x -> acc.accumulate(x.getValue());

int N = 500;
for (int j = 0; j < N; j = j + 1) {
    runForEach(data, action);
}

print("collection_foreach_lambda_hot sum=" + acc.getSum() + " count=" + acc.getSeen());
