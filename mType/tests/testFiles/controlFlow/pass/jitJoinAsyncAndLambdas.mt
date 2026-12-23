import * from "../../lib/primitives/Int.mt";
import * from "../../lib/exceptions/Exception.mt";
import * from "../../lib/exceptions/IllegalStateException.mt";
// Joins in async functions and lambdas; an arm may await.
interface IntOp { function apply(int x): int; }

function async half(int a): Promise<Int> { return a % 2 == 0 ? new Int(a / 2) : new Int(-a); }
function async failing(int a): Promise<Int> { if (a % 13 == 5) { throw new IllegalStateException("no " + a); } return new Int(a > 4 ? 1 : 2); }
function async joined(int a, bool c): Promise<Int> {
    int x = (c ? (await half(a)).getValue() : a * 3) + (a > 4 ? 1000 : 2000);
    int y = 0;
    try { y = c ? (await failing(a)).getValue() : 7; } catch (Exception e) { y = c ? 50 : 60; }
    return new Int(x + (y > 6 ? y * 10000 : y));
}
function viaLambda(int a, bool c): int {
    IntOp op = x -> x > 4 ? x : a;
    if (!c) { op = x -> (a > 2 ? 1 : 2) + x; }
    return op.apply(a + 1) * 10 + (a > 3 ? op.apply(1) : 0);
}
function async main(): Promise<Int> {
    int s = 0;
    int t = 0;
    for (int i = 0; i < 600; i++) {
        s = (s + (await joined(i % 17, i % 3 == 0)).getValue()) % 1000003;
        t = t + viaLambda(i % 7, i % 2 == 0);
    }
    print(t);
    return new Int(s);
}
print((await main()).getValue());
