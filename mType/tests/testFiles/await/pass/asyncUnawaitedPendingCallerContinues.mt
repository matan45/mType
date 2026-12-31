// MYT-684: an async function that has to wait gives its caller a pending
// promise; the caller, and the script that called the caller, go on at once.
import { Int } from "../../lib/primitives/Int.mt";

function async work(): Promise<Int> {
    print("work: start");
    await delay(2);
    print("work: after the wait");
    return 7;
}

function async main(): Promise<void> {
    Promise<Int> pending = work();
    print("main: goes on");
    Int value = await pending;
    print("main: got " + value.getValue());
}

main();
print("script: goes on");
