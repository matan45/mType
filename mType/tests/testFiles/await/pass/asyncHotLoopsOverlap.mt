// Two calls whose loops are compiled while they run, and which wait in turns:
// each keeps its own locals.
import { Int } from "../../lib/primitives/Int.mt";

// Waits that end one after the other: who waits for the same one goes on in the
// order of waiting, however long the machine takes in between.
class Rounds {
    public Promise<void>[] all;
    public constructor(int count) {
        this.all = new Promise<void>[count];
        this.all[0] = delay(5);
        for (int i = 1; i < count; i++) { this.all[i] = Rounds::after(this.all[i - 1]); }
    }
    private static function async after(Promise<void> before): Promise<void> { await before; await delay(1); }
}

class Trace { public static string text = ""; }

function async count(Rounds rounds, string name, int n, int every): Promise<Int> {
    int sum = 0;
    float half = 0.5;
    for (int i = 0; i < n; i++) {
        sum = sum + i % 7;
        half = half + 0.5;
        if (i % every == every - 1) {
            Trace::text = Trace::text + name;
            await rounds.all[i / every];
        }
    }
    if (half != 0.5 + n * 0.5) { print("half " + half); }
    return sum;
}

function async main(): Promise<void> {
    Rounds rounds = new Rounds(4);
    Promise<Int> a = count(rounds, "a", 4000, 1000);
    Promise<Int> b = count(rounds, "b", 4000, 1000);
    print((await a).getValue() + " " + (await b).getValue() + " " + Trace::text);
}

main();
