// Functions that overlap share globals and static fields: what one read before
// its wait is an old value afterwards. Read and write behind the wait is safe.
import { Int } from "../../lib/primitives/Int.mt";

int lost = 0;
int compound = 0;
class Shared { public static int kept = 0; public static int seen = 0; }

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

function async slow(Promise<void> round, int n): Promise<Int> { await round; return n; }

function async add(Rounds rounds, int n): Promise<void> {
    int before = Shared::seen;
    Shared::seen = Shared::seen + 1;
    lost = lost + (await slow(rounds.all[0], n)).getValue();
    compound += (await slow(rounds.all[1], n)).getValue();
    int value = (await slow(rounds.all[2], n)).getValue();
    Shared::kept = Shared::kept + value;
    print("add " + n + " began as number " + before + " of " + Shared::seen + ", lost " + lost);
}

function async main(): Promise<void> {
    Rounds rounds = new Rounds(3);
    Promise<void> a = add(rounds, 1);
    Promise<void> b = add(rounds, 10);
    Promise<void> c = add(rounds, 100);
    await a;
    await b;
    await c;
    print("lost " + lost + ", compound " + compound + ", kept " + Shared::kept);
}

main();
