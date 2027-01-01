import { Int } from "../../lib/primitives/Int.mt";
import * from "../../lib/collections/ArrayList.mt";
// Objects of ended blocks, live ones across a wait, and other calls that
// take the objects of the pool meanwhile.
class P { public int x; public P next; public constructor(int a) { this.x = a; } }
function async waits(int n): Promise<Int> {
    P kept = new P(n);
    int sum = 0;
    for (int i = 0; i < 3; i = i + 1) { P q = new P(n * 10 + i); sum = sum + q.x; }
    await delay(1);
    for (int i = 0; i < 3; i = i + 1) {
        P live = new P(n * 100 + i);
        await delay(0);
        sum = sum + live.x + kept.x;
    }
    return new Int(sum);
}
function churn(int rounds): int {
    int sum = 0;
    for (int i = 0; i < rounds; i = i + 1) {
        P a = new P(i); P b = new P(i + 1);
        a.next = b; b.next = a;
        sum = sum + a.next.x;
    }
    return sum;
}
function async main(): Promise<void> {
    ArrayList<Promise<Int>> calls = new ArrayList<Promise<Int>>();
    for (int i = 1; i <= 50; i = i + 1) { calls.add(waits(i)); churn(300); }
    int total = 0;
    for (int i = 0; i < 50; i = i + 1) { churn(300); Int got = await calls.get(i); total = total + got.getValue(); }
    print("total " + total);
}
main();
