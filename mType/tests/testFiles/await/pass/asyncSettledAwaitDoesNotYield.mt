// Epic decision 1: an await of a settled promise goes on at once; what is ready
// to run waits until the function really waits or returns. Node.js would let y
// go on between the two lines of x.
import { Int } from "../../lib/primitives/Int.mt";

function async settled(): Promise<Int> { return 1; }

function async x(Promise<void> gate): Promise<void> {
    await gate;
    print("x resumes");
    Int one = await settled();
    print("x goes on at once: " + one.getValue());
    await delay(1);
    print("x waited");
}

function async y(Promise<void> gate): Promise<void> {
    await gate;
    print("y resumes");
}

function async main(): Promise<void> {
    Promise<void> gate = delay(2);
    Promise<void> first = x(gate);
    Promise<void> second = y(gate);
    print("both wait");
    await second;
    await first;
}

main();
