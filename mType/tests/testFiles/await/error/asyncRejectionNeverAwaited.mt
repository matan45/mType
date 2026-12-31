// MYT-687, MYT-698: nobody awaits a call that failed at once. The script runs to
// its end, then the program says so and fails; it ended with exit code 0.
import { Int } from "../../lib/primitives/Int.mt";
import * from "../../lib/exceptions/IllegalStateException.mt";

function async broken(): Promise<Int> {
    throw new IllegalStateException("nobody waits for me");
}

broken();
print("script goes on");
