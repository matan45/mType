// MYT-684: waits of different lengths end in the order of their deadlines, not
// in the order in which they began.
import { Int } from "../../lib/primitives/Int.mt";

class Order { public static string text = ""; }

function async step(int id, int ms): Promise<void> {
    await delay(ms);
    Order::text = Order::text + id + ":" + ms + " ";
}

function async main(): Promise<void> {
    int[] waits = [90, 30, 120, 60, 1];
    Promise<void>[] steps = new Promise<void>[5];
    for (int i = 0; i < 5; i++) { steps[i] = step(i, waits[i]); }
    for (int i = 0; i < 5; i++) { await steps[i]; }
    print(Order::text);
}

main();
