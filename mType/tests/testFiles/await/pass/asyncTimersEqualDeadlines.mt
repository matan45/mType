// MYT-684: waits of the same length end in the order in which they began.
import { Int } from "../../lib/primitives/Int.mt";

class Order { public static string text = ""; }

function async step(int id): Promise<void> {
    Order::text = Order::text + "a" + id + " ";
    await delay(5);
    Order::text = Order::text + "b" + id + " ";
}

function async main(): Promise<void> {
    Promise<void>[] steps = new Promise<void>[8];
    for (int i = 0; i < 8; i++) { steps[i] = step(i); }
    await steps[7];
    print(Order::text);
}

main();
