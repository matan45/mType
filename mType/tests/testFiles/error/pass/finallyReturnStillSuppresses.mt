// MYT-572 (VM fix) guard: a return inside a finally block still suppresses the
// pending exception (Java/C# semantics), also when the finally block calls a
// method before returning. Only a RETURN of the frame that owns the finally
// suppresses; the callee's own RETURN does not.
import * from "../../lib/exceptions/RuntimeException.mt";

class Helper {
    public function note(): int { return 5; }
}

function plain(): int {
    try {
        throw new RuntimeException("lost");
    } finally {
        return 1;
    }
}

function afterCall(Helper h): int {
    try {
        throw new RuntimeException("lost too");
    } finally {
        int v = h.note();
        return v + 1;
    }
}

print("plain: " + plain());
print("after call: " + afterCall(new Helper()));

// Expected output:
// plain: 1
// after call: 6
