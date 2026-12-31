// Each of 3000 calls waits for the one before it. When the first goes on they
// follow one after the other, not one inside the other.
import { Int } from "../../lib/primitives/Int.mt";

int done = 0;

function async first(): Promise<Int> { await delay(1); done = done + 1; return 1; }

function async next(Promise<Int> before): Promise<Int> {
    int value = (await before).getValue();
    done = done + 1;
    return value + 1;
}

function async main(): Promise<void> {
    Promise<Int> last = first();
    for (int i = 1; i < 3000; i++) { last = next(last); }
    print("done before the wait: " + done);
    print((await last).getValue() + ", done: " + done);
}

main();
