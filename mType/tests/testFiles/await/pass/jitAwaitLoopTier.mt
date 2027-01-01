// MYT-694: a hot loop that waited once goes on in compiled code.
import * from "../../lib/primitives/Int.mt";
int done = 0;
function async quick(int i): Promise<Int> { return new Int(i); }
function async slow(int i): Promise<Int> { await delay(0); return new Int(i); }
function pick(int i, int every): Promise<Int> { if (i % every != every - 1) { return quick(i); } return slow(i); }
function async run(int n, int every): Promise<Int> {
    int s = 0;
    for (int i = 0; i < n; i++) {
        int k = i * 3;
        s = (s * 7 + k + (await pick(i, every)).getValue()) % 1000003;
        for (int j = 0; j < 3; j++) { s = s + j; }
    }
    done = done + 1;
    return new Int(s);
}
function async main(): Promise<Int> {
    Promise<Int> a = run(4000, 1000); Promise<Int> b = run(3000, 700); Promise<Int> c = run(2000, 3000);
    print("started " + done);
    print((await a).getValue() + " " + (await b).getValue() + " " + (await c).getValue() + " done " + done);
    return new Int(0);
}
await main();
