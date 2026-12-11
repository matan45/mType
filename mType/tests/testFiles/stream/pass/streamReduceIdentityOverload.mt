// MYT-582: Stream.reduce(identity, op) is the Java-shaped overload of
// reduce(op). The 2-arity form returns T (never null; the identity on an
// empty stream), the 1-arity form returns T? (null on an empty stream).
// (reduceWithIdentity, the older name, was removed by MYT-583.)
import * from "../../lib/stream/Streams.mt";
import * from "../../lib/primitives/Int.mt";

Int[] numbers = [1, 2, 3, 4, 5];
Int sum = Streams::of(numbers).reduce(0, (a, b) -> a + b);
print("sum: " + sum);

Int product = Streams::of(numbers).reduce(new Int(1), (a, b) -> new Int(a.getValue() * b.getValue()));
print("product: " + product);

Int[] none = new Int[0];
Int emptySum = Streams::of(none).reduce(7, (a, b) -> a + b);
print("empty with identity: " + emptySum);

Int? noIdentity = Streams::of(none).reduce((a, b) -> a + b);
if (noIdentity == null) { print("empty without identity: null"); }

Int? max = Streams::of(numbers).reduce((a, b) -> a.getValue() > b.getValue() ? a : b);
if (max != null) { print("max: " + max); }

print("seeded: " + Streams::of(numbers).reduce(10, (a, b) -> a + b));

// Expected output:
// sum: 15
// product: 120
// empty with identity: 7
// empty without identity: null
// max: 5
// seeded: 25
