// Error (MYT-577 AC2) - FAILING CANARY, tracked in MYT-624.
// min() returns Int?, so assigning it to a non-nullable Int should not compile.
// Today any nullable expression (variable or call result, of any type) may be
// assigned to a non-nullable declaration; only a literal null is rejected. The
// stream is non-empty, so nothing fails at run time either: this test fails
// until the compiler checks the assignment.
import * from "../../lib/stream/Stream.mt";
import * from "../../lib/stream/Streams.mt";
import * from "../../lib/primitives/Int.mt";

Int m = Streams::of<Int>([new Int(2), new Int(1)]).min((a, b) -> a.getValue() - b.getValue());
print("compiled; min " + m.getValue());
