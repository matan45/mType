// MYT-719: an async body started by a reflective call catches the rejection of
// what it awaits, and an exception that waits in a finally block goes on after
// an await there. The rejection went past the catch, to the caller.
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/exceptions/Exception.mt";
import * from "../../lib/exceptions/RuntimeException.mt";
import * from "../../lib/reflect/Class.mt";

class Worker {
    public constructor() { }
    public function async work(int a): Promise<Int> {
        int x = a * 100;
        try {
            await delayReject(5, new RuntimeException("no"));
            print("not here");
        } catch (Exception e) {
            print("caught " + e.getMessage());
            x = x + 1;
        }
        try {
            try {
                throw new RuntimeException("later");
            } finally {
                await delay(3);
                print("finally");
            }
        } catch (Exception e) {
            print("then " + e.getMessage());
            x = x + 1;
        }
        return new Int(x);
    }
}

function async main(): Promise<void> {
    Object[] args = new Object[1];
    args[0] = new Int(7);
    Promise<Int> started = (Promise<Int>) Class::forName("Worker").getMethod("work", 1).invoke(new Worker(), args);
    print("main waits");
    try {
        print("got " + await started);
    } catch (Exception e) {
        print("main caught " + e.getMessage());
    }
}
await main();
