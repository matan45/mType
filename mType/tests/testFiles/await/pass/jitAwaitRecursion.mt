// MYT-694: every level of a recursion waits for the next.
import * from "../../lib/primitives/Int.mt";
string trace = "";
function async down(int n, int wait): Promise<Int> {
    if (n == 0) { if (wait > 0) { await delay(0); } return new Int(1); }
    Promise<Int> p = down(n - 1, wait);
    if (wait > 0) { trace = trace + n; }
    Int v = await p;
    if (wait > 0) { trace = trace + "<" + n; }
    return new Int(v.getValue() + n);
}
function async main(): Promise<Int> {
    int s = 0;
    for (int i = 0; i < 200; i++) { s = s + (await down(6, 0)).getValue(); }
    Int v = await down(6, 1);
    print(s + " " + v.getValue() + " " + trace);
    return new Int(0);
}
await main();
