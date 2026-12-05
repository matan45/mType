// MYT-572 hot variant: filter/limit/distinct/sortedWith pipelines and a
// throwing terminal run 2000 times so the stream methods and iterators are
// compiled. Each inner sequence has 8 elements, under the MYT-254 depth-2 OSR
// threshold. Totals must match the cold arithmetic.
import * from "../../lib/stream/Stream.mt";
import * from "../../lib/stream/Streams.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/exceptions/RuntimeException.mt";

Int[] data = [new Int(5), new Int(3), new Int(8), new Int(1), new Int(3), new Int(9), new Int(2), new Int(8)];
int predicateCalls = 0;
int limited = 0;
int distinctCount = 0;
int sortedFirst = 0;
int thrown = 0;
for (int round = 0; round < 2000; round++) {
    limited = limited + Streams::of<Int>(data)
        .filter(x -> {
            predicateCalls = predicateCalls + 1;
            return x.getValue() > 2;
        })
        .limit(2)
        .count();
    distinctCount = distinctCount + Streams::of<Int>(data).distinct().count();
    Int[] sorted = Streams::of<Int>(data).sortedWith((a, b) -> a.getValue() - b.getValue()).limit(1).toArray();
    sortedFirst = sortedFirst + sorted[0].getValue();
    try {
        Streams::of<Int>(data).forEach(x -> {
            if (x.getValue() == 9) {
                throw new RuntimeException("nine");
            }
        });
    } catch (RuntimeException e) {
        thrown = thrown + 1;
    }
}
print("limited " + limited + ", predicate calls " + predicateCalls);
print("distinct " + distinctCount + ", sorted first " + sortedFirst + ", thrown " + thrown);

// Expected output:
// limited 4000, predicate calls 4000
// distinct 12000, sorted first 2000, thrown 2000
