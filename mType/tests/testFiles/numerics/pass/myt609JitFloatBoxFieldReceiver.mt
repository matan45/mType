// MYT-609: `acc + h.f` on a Float field unboxes it with getValue(). The field
// holds the bare float (lazy re-boxing); the interpreter boxes such a
// receiver before the call, and JIT-compiled code now does too. It failed
// with "cannot call method 'getValue'" (it used to crash).
import * from "../../lib/primitives/Float.mt";

class H {
    public Float f;
    public constructor(Float f) { this.f = f; }
}

function total(H h): float {
    float acc = 0.0;
    for (int i = 0; i < 3000; i = i + 1) {
        acc = acc + h.f;
    }
    return acc;
}

H h = new H(new Float(1.5));
print(total(h));

// Expected output:
// 4500
