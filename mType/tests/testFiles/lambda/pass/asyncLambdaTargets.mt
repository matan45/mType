// MYT-744: where an async lambda may go besides a method that returns a
// Promise: to a void method (nobody waits for it) and to one that returns
// Object, which a promise is. For Promise<void> a call without a result will do.
import * from "../../lib/primitives/Int.mt";

interface Act { function run(int n): void; }
interface Any { function run(int n): Object; }
interface Job { function run(int n): Promise<void>; }

function async main(): Promise<void> {
    Act act = async n -> { await delay(1); print("later " + n); };
    act.run(1);
    await delay(20);
    Act early = async n -> { if (n > 1) { return; } print("one"); };
    early.run(1);
    early.run(2);

    Any any = async n -> new Int(n);
    Object result = any.run(3);
    print(result isClassOf Promise);

    Job shown = async n -> print("job " + n);
    await shown.run(4);
    Job stops = async n -> { if (n > 4) { return; } print("not five"); };
    await stops.run(4);
    await stops.run(5);
    print("done");
}
main();
