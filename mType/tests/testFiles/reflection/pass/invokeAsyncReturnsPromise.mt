// MYT-538 pin: Method.invoke on an async method runs the method and returns
// its Promise (not the resolved value), and `await` on that result completes.
// The reflection rewrite (MYT-549/550) must keep this. Reading the resolved
// value through the Object-typed result does not work today: see the canary
// invokeAsyncAwaitGivesValue.mt.
import * from "../../lib/reflect/Class.mt";

class Payload {
    public int v;

    public constructor(int v) {
        this.v = v;
    }
}

class Fetcher {
    public int calls;

    public constructor() {
        this.calls = 0;
    }

    public function async fetch(): Promise<Payload> {
        this.calls = this.calls + 1;
        return new Payload(41);
    }
}

Method m = Class::forName("Fetcher").getDeclaredMethod("fetch", 0);
Object[] noArgs = new Object[0];
Fetcher fetcher = new Fetcher();
print("isAsync: " + m.isAsync());
Object pending = m.invoke(fetcher, noArgs);
print("result is the payload: " + (pending isClassOf Payload));
print("body ran: " + fetcher.calls);
Object awaited = await m.invoke(fetcher, noArgs);
print("await completed, body ran: " + fetcher.calls);

// Expected output:
// isAsync: true
// result is the payload: false
// body ran: 1
// await completed, body ran: 2
