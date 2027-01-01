import * from "../../lib/primitives/Int.mt";

function async five(): Promise<Int> {
    return new Int(5);
}

function async work(): Promise<void> {
    print("1");
    Int n = await five();       // settled already: no wait
    print("2, n is " + n.getValue());
    await delay(0);             // lets everything else run first
    print("4");
}

Promise<void> done = work();
print("3");
await done;
