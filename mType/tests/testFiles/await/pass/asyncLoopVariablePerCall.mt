// Each call started in a loop keeps the values of its own round.
import { Int } from "../../lib/primitives/Int.mt";
import * from "../../lib/collections/ArrayList.mt";

interface Job { function async run(): Promise<Int>; }

class Trace { public static string text = ""; }

function async job(int i, string name): Promise<void> {
    int twice = i * 2;
    await delay(1);
    Trace::text = Trace::text + name + i + "/" + twice + " ";
}

function async main(): Promise<void> {
    ArrayList<Promise<void>> calls = new ArrayList<Promise<void>>();
    for (int i = 0; i < 4; i++) { calls.add(job(i, "f")); }
    int k = 4;
    while (k > 0) {
        k = k - 1;
        int mine = k;
        Job lambda = async () -> { await delay(1); Trace::text = Trace::text + "l" + mine + " "; return mine; };
        lambda.run();
    }
    for (Promise<void> call : calls) { await call; }
    await delay(20);
    print(Trace::text);
}

main();
