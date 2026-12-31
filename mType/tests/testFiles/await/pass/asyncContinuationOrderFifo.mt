// MYT-689: what waits for a promise goes on after the code that settled it, and
// after what was ready before it: a job a job makes is the last in the queue.
// (Running it inside the settling call would print d behind a, e behind d.)
import { Int } from "../../lib/primitives/Int.mt";

function async after(string name, Promise<void> before): Promise<void> {
    await before;
    print(name);
}

Promise<void> gate = delay(2);
Promise<void> a = after("a", gate);
Promise<void> d = after("d waited for a", a);
after("b", gate);
Promise<void> e = after("e waited for d", d);
after("c", gate);
print("all wait");
await e;
print("end");
