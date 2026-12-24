// MYT-743: as myt743UncaughtAfterAwait, for a function that has waited before
// it fails.
import * from "../../lib/exceptions/Exception.mt";
import * from "../../lib/primitives/Int.mt";

function async late(int id): Promise<Int> {
    await delay(5);
    throw new Exception("too late for " + id);
}
await late(3);
