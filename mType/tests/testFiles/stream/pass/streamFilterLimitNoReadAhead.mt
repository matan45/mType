// MYT-572: filter does not read ahead. In filter(p).limit(k), p runs on no
// element after the k-th match. FilteringIterator.next() used to look for the
// next match before returning, so here p ran over all 1000 elements (and on an
// infinite source it would never return).
import * from "../../lib/stream/Stream.mt";
import * from "../../lib/stream/Streams.mt";
import * from "../../lib/primitives/Int.mt";

Int[] data = new Int[1000];
for (int i = 0; i < 1000; i++) {
    data[i] = new Int(i + 1);
}

int tests = 0;
int count = Streams::of<Int>(data)
    .filter(x -> {
        tests = tests + 1;
        return x.getValue() <= 2;
    })
    .limit(2)
    .count();
print("matches: " + count);
print("predicate calls: " + tests);

int evens = 0;
string firstEvens = "";
Streams::of<Int>(data)
    .filter(x -> {
        evens = evens + 1;
        return x.getValue() % 2 == 0;
    })
    .limit(3)
    .forEach(x -> { firstEvens = firstEvens + x.getValue() + " "; });
print("first evens: " + firstEvens);
print("predicate calls: " + evens);

// Expected output:
// matches: 2
// predicate calls: 2
// first evens: 2 4 6
// predicate calls: 6
