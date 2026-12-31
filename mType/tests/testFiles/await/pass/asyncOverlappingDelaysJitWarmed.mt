// MYT-684: overlapping waits of functions that are already compiled, one of
// them called by another compiled one.
import { Int } from "../../lib/primitives/Int.mt";

class Order { public static string text = ""; }

function async pause(int ms): Promise<Int> {
    if (ms > 0) { await delay(ms); }
    return ms;
}

function async named(string name, int ms): Promise<Int> {
    Int got = await pause(ms);
    if (ms > 0) { Order::text = Order::text + name + " "; }
    return got;
}

function async main(): Promise<void> {
    int sum = 0;
    for (int i = 0; i < 300; i++) { sum = sum + (await named("none", 0)).getValue(); }
    Promise<Int> a = named("long", 80);
    Promise<Int> b = named("short", 5);
    Promise<Int> c = named("middle", 40);
    Order::text = Order::text + "started ";
    sum = sum + (await a).getValue() + (await b).getValue() + (await c).getValue();
    print(Order::text + sum);
}

main();
