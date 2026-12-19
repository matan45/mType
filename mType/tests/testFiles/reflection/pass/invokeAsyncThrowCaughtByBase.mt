// MYT-647: adopting the body's promise keeps rejections as they were: an
// exception thrown by an async method reaches a catch of its base type, and a
// body that catches its own exception gives its value.
import * from "../../lib/reflect/Class.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/exceptions/Exception.mt";
import * from "../../lib/exceptions/IllegalStateException.mt";

class Remote {
    public constructor() { }

    public function async fail(): Promise<Int> {
        throw new IllegalStateException("offline");
    }

    public function async recover(): Promise<Int> {
        try {
            throw new IllegalStateException("retry");
        } catch (IllegalStateException e) {
            return new Int(7);
        }
    }
}

Object[] none = new Object[0];
Class cls = Class::forName("Remote");
Remote remote = new Remote();
try {
    Object never = await cls.getMethod("fail", 0).invoke(remote, none);
    print("FAIL: resolved");
} catch (Exception e) {
    print("caught as Exception: " + e.getMessage());
}
Object recovered = await cls.getMethod("recover", 0).invoke(remote, none);
Int r = (Int) recovered;
print("recovered value: " + r.getValue());

// Expected output:
// caught as Exception: offline
// recovered value: 7
