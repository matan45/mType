// MYT-550: an async method invoked exactly (a static one with a null
// receiver, an instance one through the override) still returns a Promise.
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/reflect/Class.mt";

class Payload {
    public int v;

    public constructor(int v) {
        this.v = v;
    }
}

class Service {
    public int calls;

    public constructor() {
        this.calls = 0;
    }

    public static function async make(int v): Promise<Payload> {
        return new Payload(v);
    }

    public function async fetch(): Promise<Payload> {
        this.calls = this.calls + 1;
        return new Payload(5);
    }
}

class CachedService extends Service {
    public constructor() : super() { }

    public function async fetch(): Promise<Payload> {
        this.calls = this.calls + 10;
        return new Payload(6);
    }
}

Object[] arg = new Object[1];
arg[0] = new Int(9);
Method make = Class::forName("Service").getMethod("make", 1);
Object pending = make.invoke(null, arg);
print("static async gives a promise: " + !(pending isClassOf Payload));
Object done = await make.invoke(null, arg);
print("static awaited");

Object[] none = new Object[0];
CachedService cached = new CachedService();
Method fetch = Class::forName("Service").getMethod("fetch", 0);
Object fetched = await fetch.invoke(cached, none);
print("override ran: " + cached.calls);

// Expected output:
// static async gives a promise: true
// static awaited
// override ran: 10
