// MYT-693: the promise the caller got is the one that settles. Awaited when it
// has settled long ago, several times, it gives its value at once.
import { Int } from "../../lib/primitives/Int.mt";

class Trace { public static string text = ""; }

function async work(int n): Promise<Int> {
    await delay(1);
    Trace::text = Trace::text + "w" + n + " ";
    return n * 10;
}

function async main(): Promise<void> {
    Promise<Int> one = work(1);
    Promise<Int> two = work(2);
    print("before the wait: [" + Trace::text + "]");
    await delay(40);
    print("after the wait: [" + Trace::text + "]");
    print((await two).getValue() + " " + (await one).getValue() + " " + (await two).getValue());
    Promise<Int> alias = one;
    print(alias == one);
    print((await alias).getValue());
}

main();
