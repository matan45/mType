// delay(0) waits like any other delay: its promise is pending until the
// event loop runs the timer, so other work gets a turn.

import { Int } from "../../lib/primitives/Int.mt";

print("=== Async Pending Zero Ms Delay ===");

function async main(): Promise<Int> {
    print("main: before zero-ms await");
    await delay(0);
    print("main: after zero-ms await");
    print("OK");
    return new Int(0);
}

main();
