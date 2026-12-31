// MYT-685: a catch block that waits still has its exception afterwards, and can
// throw it on; another call that catches its own meanwhile does not change it.
import { Int } from "../../lib/primitives/Int.mt";
import * from "../../lib/exceptions/Exception.mt";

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

function async handle(Rounds rounds, string name, bool again): Promise<Int> {
    try {
        if (name != "") { throw new Exception(name); }
        return 0;
    } catch (Exception e) {
        await rounds.all[0];
        print("in the catch of " + e.getMessage());
        await rounds.all[1];
        if (again) { throw e; }
        return strLength(e.getMessage());
    }
}

function async main(): Promise<void> {
    Rounds rounds = new Rounds(2);
    Promise<Int> one = handle(rounds, "one", false);
    Promise<Int> three = handle(rounds, "three", true);
    print("both wait");
    print((await one).getValue());
    try {
        print((await three).getValue());
    } catch (Exception e) {
        print("thrown on: " + e.getMessage());
    }
}

main();
