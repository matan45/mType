// Pins the present-vs-absent branches for class-level annotation reflection.
//
// hasAnnotation(name) checks presence; getAnnotation(name) returns null on a
// miss (the native returns 0 and the wrapper turns it into null; MYT-554
// annotationMissingReturnsNull.mt pins the miss on every target). This test
// pins the present path.

import * from "../../lib/reflect/Class.mt";
import * from "../../lib/reflect/Annotation.mt";

annotation Tagged {
    string label = "x";
}

@Tagged(label = "present")
class WithAnnotation { }

class WithoutAnnotation { }

Class withCls = Class::forName("WithAnnotation");
Class withoutCls = Class::forName("WithoutAnnotation");

print("Presence checks (hasAnnotation is the reliable predicate):");
print("  WithAnnotation.hasAnnotation(Tagged)=" + withCls.hasAnnotation("Tagged"));
print("  WithAnnotation.hasAnnotation(Missing)=" + withCls.hasAnnotation("Missing"));
print("  WithoutAnnotation.hasAnnotation(Tagged)=" + withoutCls.hasAnnotation("Tagged"));

if (withCls.hasAnnotation("Tagged")) {
    Annotation? present = withCls.getAnnotation("Tagged");
    if (present != null) {
        print("Round-trip on present annotation:");
        print("  label=" + present.getString("label"));
    }
}

print("Test passed");
