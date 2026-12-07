// MYT-637: a stream pipeline (filter, map, limit, forEach) run 200 times at
// the bottom of a recursion 400 frames deep. Under the JIT the process died
// of a native stack overflow from depth 200 (0xC00000FD, no message).

import * from "../../lib/collections/ArrayList.mt";
import * from "../../lib/stream/Stream.mt";
import * from "../../lib/stream/Streams.mt";
import * from "../../lib/functional/Predicate.mt";
import * from "../../lib/functional/Function.mt";
import * from "../../lib/functional/Consumer.mt";
import * from "../../lib/primitives/Int.mt";

function pipeline(ArrayList<Int> data): int {
    int[] sum = [0];
    data.stream()
        .filter(x -> x.getValue() % 2 == 0)
        .map(x -> new Int(x.getValue() * 3))
        .limit(100)
        .forEach(x -> { sum[0] = sum[0] + x.getValue(); });
    return sum[0];
}

function nest(int d, ArrayList<Int> data): int {
    if (d == 0) {
        int t = 0;
        for (int r = 0; r < 200; r++) {
            t = t + pipeline(data);
        }
        return t;
    }
    return nest(d - 1, data);
}

ArrayList<Int> data = new ArrayList<Int>();
for (int i = 0; i < 1000; i++) {
    data.add(new Int(i));
}
print("depth 400: " + nest(400, data));

// Expected output:
// depth 400: 5940000
