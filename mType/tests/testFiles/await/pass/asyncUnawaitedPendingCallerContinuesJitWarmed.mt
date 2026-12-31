// MYT-684: the same from code that was compiled while nothing waited: the call
// that has to wait gives a pending promise, and its effects happen once.
import { Int } from "../../lib/primitives/Int.mt";

class Trace {
    public static int started = 0;
    public static int finished = 0;
}

function async hot(int i): Promise<Int> {
    Trace::started = Trace::started + 1;
    if (i >= 300) { await delay(1); }
    Trace::finished = Trace::finished + 1;
    return i;
}

function async main(): Promise<void> {
    Promise<Int>[] calls = new Promise<Int>[400];
    int wentOn = 0;
    for (int i = 0; i < 400; i++) {
        int before = Trace::finished;
        calls[i] = hot(i);
        if (Trace::finished == before) { wentOn = wentOn + 1; }
    }
    print("callers that went on: " + wentOn);
    print("started " + Trace::started + ", finished " + Trace::finished);
    int sum = 0;
    for (int i = 0; i < 400; i++) { sum = sum + (await calls[i]).getValue(); }
    print("sum " + sum);
    print("started " + Trace::started + ", finished " + Trace::finished);
}

main();
