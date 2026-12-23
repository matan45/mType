// Test: two invocations wait for each other below a native's callback. The
// inner wait cannot end, because what would settle its promise is waiting
// underneath it: a clear error, not a hang and not a wrong value.
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/reflect/Class.mt";
import * from "../../lib/reflect/Method.mt";

class Other { public static Object? promise = null; }

function async slow(): Promise<Int> { await delay(3); return new Int(1); }
function async waitForOther(): Promise<Int> {
    Object? other = Other::promise;
    if (other != null) { Object value = await other; return (Int) value; }
    return new Int(0);
}

class Slow { public function toString(): string { Promise<Int> p = slow(); return "slow"; } }
class Waits { public function toString(): string { Promise<Int> p = waitForOther(); return "waits"; } }

class Work {
    public function async first(): Promise<Int> {
        await delay(1);
        string s = "" + new Slow();
        await delay(1);
        return new Int(1);
    }
    public function async second(): Promise<Int> {
        await delay(2);
        string s = "" + new Waits();
        return new Int(2);
    }
}

Work work = new Work();
Object[] none = new Object[0];
Object first = work.getClass().getMethod("first", 0).invoke(work, none);
Other::promise = first;
Object second = work.getClass().getMethod("second", 0).invoke(work, none);
Object a = await first;
Object b = await second;
print("unreachable");
