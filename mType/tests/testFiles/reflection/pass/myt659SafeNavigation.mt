// MYT-659: `m?.invoke(...)` and `f?.get(...)` still short-circuit on a
// null receiver and call the native otherwise.
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/reflect/Class.mt";

class Target {
    public int count;

    public constructor() {
        this.count = 4;
    }

    public function twice(int x): int {
        return x * 2;
    }
}

function pick(bool real): Method? {
    if (real) {
        return Class::forName("Target").getMethod("twice", 1);
    }
    return null;
}

function pickField(bool real): Field? {
    if (real) {
        return Class::forName("Target").getField("count");
    }
    return null;
}

Object[] args = new Object[1];
args[0] = new Int(21);
Target t = new Target();
Method? none = pick(false);
Method? some = pick(true);
Object? skipped = none?.invoke(t, args);
Object? called = some?.invoke(t, args);
print("null receiver: " + (skipped == null));
print("real receiver: " + called);
Field? noField = pickField(false);
Field? field = pickField(true);
print("null field: " + (noField?.get(t) == null));
print("real field: " + field?.get(t));

// Expected output:
// null receiver: true
// real receiver: 42
// null field: true
// real field: 4
