// Error (MYT-577 AC2), was the failing canary of MYT-624.
// min() returns Int?, so assigning it to a non-nullable Int does not compile.
// Any nullable expression (variable or call result, of any type) used to be
// assignable to a non-nullable declaration; only a literal null was rejected.
// The stream is non-empty, so nothing failed at run time either.
import * from "../../lib/stream/Stream.mt";
import * from "../../lib/stream/Streams.mt";
import * from "../../lib/primitives/Int.mt";

Int m = Streams::of<Int>([new Int(2), new Int(1)]).min((a, b) -> a.getValue() - b.getValue());
print("compiled; min " + m.getValue());
