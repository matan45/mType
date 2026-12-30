// Reflectively WRITE a static int field.
// staticFieldAccess.mt only reads; this drives the write side through
// Field.set(null, v) (MYT-553: a static field takes a null receiver).

import * from "../../lib/reflect/Class.mt";
import * from "../../lib/reflect/Field.mt";
import * from "../../lib/primitives/Int.mt";

class Globals {
    public static int counter = 5;
    public static int threshold = 100;
}

print("Direct read before set:");
print("  counter=" + Globals::counter);
print("  threshold=" + Globals::threshold);

Class globalsClass = Class::forName("Globals");
Field counterField = globalsClass.getDeclaredField("counter");
Field thresholdField = globalsClass.getDeclaredField("threshold");

print("isStatic flags:");
print("  counter.isStatic=" + counterField.isStatic());
print("  threshold.isStatic=" + thresholdField.isStatic());

counterField.set(null, new Int(99));
thresholdField.set(null, new Int(250));

print("After reflective writes - direct read:");
print("  counter=" + Globals::counter);
print("  threshold=" + Globals::threshold);

print("After reflective writes - reflective read:");
print("  counter=" + counterField.get(null));
print("  threshold=" + thresholdField.get(null));

print("Test passed");
