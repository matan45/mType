// MYT-716 canary (skipped until fixed; found by MYT-659, MYT-686 AC1): an
// async method invoked reflectively from a script function suspends on a
// pending await and is resumed later by the event loop. Expected: it resumes
// with its own arguments, and the caller's await gets its value, as for a
// direct call of the same method. Today it never resumes (HEAD) or resumes
// with a wrong local (no Method.invoke frame since MYT-659).
import * from "../../lib/reflect/Class.mt";
import { Int } from "../../lib/primitives/Int.mt";

class Service {
    public constructor() { }

    public function async slow(int x): Promise<Int> {
        await delay(1);
        print("resumed " + x);
        return new Int(x * 2);
    }
}

function async caller(): Promise<Int> {
    Method m = Class::forName("Service").getMethod("slow", 1);
    Object[] args = new Object[1];
    args[0] = 21;
    print("calling");
    Object pending = m.invoke(new Service(), args);
    print("returned before the body resumed");
    Object v = await pending;
    print("caller got " + ((Int) v).getValue());
    return new Int(1);
}

caller();

// Expected output:
// calling
// returned before the body resumed
// resumed 21
// caller got 42
