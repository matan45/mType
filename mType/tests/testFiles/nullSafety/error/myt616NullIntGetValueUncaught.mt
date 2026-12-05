// MYT-616: getValue() on a null Int that nothing catches is reported as a
// null receiver at the call's line (it was "Cannot unbox Int: unexpected value
// type" at <unknown>:1:1). No exception class is imported here, so the error
// surfaces as the run-time error itself.

import * from "../../lib/primitives/Int.mt";

Int[] xs = new Int[1];
int v = xs[0].getValue();
print("should not reach: " + v);
