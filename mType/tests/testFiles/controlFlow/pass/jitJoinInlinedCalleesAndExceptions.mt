import * from "../../lib/primitives/Int.mt";
import * from "../../lib/exceptions/Exception.mt";
import * from "../../lib/exceptions/IllegalStateException.mt";
// Joins inside a small callee that is compiled into its caller, and arms that
// call or throw.
class Box {
    public int v;
    public constructor(int v) { this.v = v; }
    public function sign(): int { return this.v > 4 ? 1 : (this.v == 4 ? 0 : -1); }
    public function choose(int a, bool c): int { if (c) { return this.v + a; } return c ? 1 : this.v - a; }
    public function self(bool c, Box other): Box { return c ? this : other; }
}

function risky(int a): int { if (a % 10 == 7) { throw new IllegalStateException("risky " + a); } return a; }
function inlined(Box b, Box o, int a, bool c): int { return b.sign() * 10000 + b.choose(a, c) * 100 + b.self(c, o).v; }
function armsCall(Box b, int a, bool c): int { return (c ? b.choose(a, a > 3) : risky(a)) + (c ? risky(1) : b.sign()); }
function throwInArm(int a, bool c): int { return 5 + (c ? a : (a > 8 ? risky(7) : 2)); }
function guarded(int a, bool c): int {
    int r = 0;
    try { r = (c ? risky(a) : a * 2) + (a > 4 ? 100 : 200); }
    catch (Exception e) { r = c ? -1 : -2; }
    finally { r = r + (c ? 1000 : 2000); }
    return r;
}
function guardedCall(int a): int {
    int r = 0;
    try { r = 1 + risky(a); } catch (IllegalStateException e) { r = strLength(e.getMessage()) * 1000; }
    return r;
}

function drive(int n): string {
    int s1 = 0; int s2 = 0; int s3 = 0; int s4 = 0; int s5 = 0; int caught = 0;
    Box o = new Box(50);
    for (int i = 0; i < n; i++) {
        int a = i % 11;
        bool c = i % 2 == 0;
        Box b = new Box(i % 9);
        s1 = s1 + inlined(b, o, a, c);
        try { s2 = s2 + armsCall(b, a, c); } catch (Exception e) { caught = caught + strLength(e.getMessage()); }
        try { s3 = s3 + throwInArm(a, c); } catch (Exception e) { caught = caught + 1000; }
        s4 = s4 + guarded(a, c);
        s5 = s5 + guardedCall(i);
    }
    return s1 + " " + s2 + " " + s3 + " " + s4 + " " + s5 + " " + caught;
}
print(drive(50)); print(drive(700)); print(drive(700));
