// MYT-538 canary for MYT-647 (found while pinning invokeAsyncReturnsPromise):
// awaiting the result of Method.invoke on an async method should give the
// resolved value. Today the invoke returns a Promise resolved with the
// method's own Promise, so one `await` gives a promise and casting it to the
// payload class fails with "Cannot cast primitive type".
import * from "../../lib/reflect/Class.mt";

class Payload {
    public int v;

    public constructor(int v) {
        this.v = v;
    }
}

class Fetcher {
    public constructor() { }

    public function async fetch(): Promise<Payload> {
        return new Payload(41);
    }
}

Method m = Class::forName("Fetcher").getDeclaredMethod("fetch", 0);
Object[] noArgs = new Object[0];
Object awaited = await m.invoke(new Fetcher(), noArgs);
Payload p = (Payload) awaited;
print("awaited value: " + p.v);

// Expected output:
// awaited value: 41
