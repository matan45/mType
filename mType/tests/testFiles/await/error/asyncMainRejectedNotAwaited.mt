// MYT-687: a script that calls its async main without await, which fails after
// a wait: the usual last line of a script must not hide the error.
import { Int } from "../../lib/primitives/Int.mt";
import * from "../../lib/exceptions/Exception.mt";

function async main(): Promise<void> {
    print("main starts");
    await delay(1);
    int[] numbers = new int[2];
    print(numbers[2]);
}

main();
