// MYT-687, MYT-696: a function awaits its own promise. Nothing can settle it:
// an error that names the await, not a silent end and not a hang.
import { Int } from "../../lib/primitives/Int.mt";

class Own { public static Promise<Int>? promise = null; }

function async waitForMyself(): Promise<Int> {
    await delay(1);
    Promise<Int>? mine = Own::promise;
    if (mine == null) { return 0; }
    print("waits for itself");
    return await mine;
}

Promise<Int> promise = waitForMyself();
Own::promise = promise;
print("got " + (await promise).getValue());
