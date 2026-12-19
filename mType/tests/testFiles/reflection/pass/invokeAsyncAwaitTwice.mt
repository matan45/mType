// MYT-647: the Promise that Method.invoke returns can be awaited more than
// once; each await gives the same value (one level unwrapped, not two).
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

Object[] none = new Object[0];
Object pending = Class::forName("Fetcher").getDeclaredMethod("fetch", 0).invoke(new Fetcher(), none);
Object first = await pending;
Object second = await pending;
Payload a = (Payload) first;
Payload b = (Payload) second;
print("first: " + a.v);
print("second: " + b.v);
print("same object: " + (first == second));

// Expected output:
// first: 41
// second: 41
// same object: true
