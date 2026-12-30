// MYT-552 AC9: a target that throws on some iterations of a hot loop (20000
// iterations reach OSR; the throw is in the target, whose function gets
// JIT-compiled) is wrapped the same way in both tiers, and the loop goes on.
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/reflect/Class.mt";
import * from "../../lib/exceptions/Exception.mt";
import * from "../../lib/exceptions/IllegalStateException.mt";

class Risky {
    public constructor() { }

    public function check(int i): int {
        if (i == 15000 || i % 3001 == 0) {
            throw new IllegalStateException("bad " + i);
        }
        return i % 7;
    }
}

Method check = Class::forName("Risky").getMethod("check", 1);
Risky risky = new Risky();
Object[] arg = new Object[1];
int sum = 0;
int wrapped = 0;
int causesOk = 0;
string last = "";
for (int i = 0; i < 20000; i = i + 1) {
    arg[0] = new Int(i);
    try {
        sum = sum + (int) check.invoke(risky, arg);
    } catch (InvocationTargetException e) {
        wrapped = wrapped + 1;
        Exception? cause = e.getCause();
        if (cause != null && cause isClassOf IllegalStateException) {
            causesOk = causesOk + 1;
        }
        last = e.getMessage();
    }
}
print("sum: " + sum);
print("wrapped: " + wrapped + ", causes ok: " + causesOk);
print("last: " + last);

// Expected output:
// sum: 59970
// wrapped: 8, causes ok: 8
// last: IllegalStateException: bad 18006
