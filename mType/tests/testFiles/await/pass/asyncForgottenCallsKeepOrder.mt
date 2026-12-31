// Calls nobody awaits, made by functions that have ended: they run on, and the
// order stays: who began to wait first goes on first.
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

function async log(Rounds rounds, string name, int waits): Promise<void> {
    for (int i = 0; i < waits; i++) {
        await rounds.all[i];
        Trace::text = Trace::text + name + i + " ";
    }
}

function fire(Rounds rounds): void { log(rounds, "x", 3); log(rounds, "y", 2); }
function async fireAsync(Rounds rounds): Promise<void> { log(rounds, "z", 1); fire(rounds); }

Rounds rounds = new Rounds(4);
fire(rounds);
await fireAsync(rounds);
print("nothing yet: [" + Trace::text + "]");
await rounds.all[3];
print(Trace::text);
