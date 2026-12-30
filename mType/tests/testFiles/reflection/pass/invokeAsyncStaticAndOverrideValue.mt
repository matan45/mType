// MYT-647: one await gives the value for a static async method invoked on a
// null receiver and for an overridden async method (the override's value).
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
Object made = await Class::forName("Service").getMethod("make", 1).invoke(null, arg);
Payload p = (Payload) made;
print("static value: " + p.v);

Object[] none = new Object[0];
CachedService cached = new CachedService();
Object fetched = await Class::forName("Service").getMethod("fetch", 0).invoke(cached, none);
Payload q = (Payload) fetched;
print("override value: " + q.v + ", calls: " + cached.calls);

// Expected output:
// static value: 9
// override value: 6, calls: 10
