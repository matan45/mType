// MYT-577: every new terminal on an empty stream, in one place. Nullable
// results are null, fold returns its identity, the sums are 0 and
// joinToString is "". (average throws: stream/error/streamAverageEmptyThrows.)
import * from "../../lib/stream/Stream.mt";
import * from "../../lib/stream/Streams.mt";
import * from "../../lib/primitives/Int.mt";

function show(Int? v): string {
    if (v == null) { return "null"; }
    return "" + v.getValue();
}

print("findFirst " + show(Streams::empty<Int>().findFirst()));
print("min " + show(Streams::empty<Int>().min((a, b) -> a.getValue() - b.getValue())));
print("max " + show(Streams::empty<Int>().max((a, b) -> a.getValue() - b.getValue())));
print("reduce " + show(Streams::empty<Int>().reduce((a, b) -> new Int(a.getValue() + b.getValue()))));
print("minBy " + show(Streams::empty<Int>().minBy<Int>(x -> x)));
print("maxBy " + show(Streams::empty<Int>().maxBy<Int>(x -> x)));
print("fold " + Streams::empty<Int>().fold<Int>(new Int(5), (acc, x) -> new Int(0)).getValue());
print("sumInt " + Streams::empty<Int>().sumInt(x -> x.getValue()));
print("sumFloat " + Streams::empty<Int>().sumFloat(x -> x.getValue() * 1.0));
print("joinToString [" + Streams::empty<Int>().joinToString(", ") + "]");
print("filtered to empty " + show(Streams::of<Int>([new Int(1)]).filter(x -> x.getValue() > 1).min((a, b) -> a.getValue() - b.getValue())));

// Expected output:
// findFirst null
// min null
// max null
// reduce null
// minBy null
// maxBy null
// fold 5
// sumInt 0
// sumFloat 0
// joinToString []
// filtered to empty null
