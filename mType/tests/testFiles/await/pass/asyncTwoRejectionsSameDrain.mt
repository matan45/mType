// MYT-692: functions that overlap and are rejected at the same time each catch
// their own exception, and the one they wait for together is one object.
import { Int } from "../../lib/primitives/Int.mt";
import * from "../../lib/exceptions/Exception.mt";
import * from "../../lib/exceptions/RuntimeException.mt";

class Kept { public static Exception? first = null; }

function async rejected(Promise<void> gate, string text): Promise<Int> {
    await gate;
    throw new RuntimeException(text);
}

function async watch(string name, Promise<Int> call): Promise<Int> {
    int cleaned = 0;
    try {
        return (await call).getValue();
    } catch (Exception e) {
        print(name + " caught " + e.getMessage());
        Exception? before = Kept::first;
        if (before != null) { print(name + " got the same object: " + (before == e)); }
        Kept::first = e;
        return -1;
    } finally {
        cleaned = cleaned + 1;
        print(name + " cleaned " + cleaned);
    }
}

function async main(): Promise<void> {
    Promise<void> gate = delay(2);
    Promise<Int> one = rejected(gate, "one");
    Promise<Int> two = rejected(gate, "two");
    Promise<Int> a = watch("a", one);
    Promise<Int> b = watch("b", two);
    Promise<Int> c = watch("c", two);
    print("all wait");
    print((await a).getValue() + (await b).getValue() + (await c).getValue());
}

main();
