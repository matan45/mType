// MYT-538 canary for MYT-554: Annotation.getName() returns the annotation's
// name. Today Annotation.mt returns "".
import * from "../../lib/reflect/Class.mt";
import * from "../../lib/reflect/Annotation.mt";

annotation Tagged {
    string label = "x";
}

@Tagged(label = "present")
class WithAnnotation { }

Annotation? a = Class::forName("WithAnnotation").getAnnotation("Tagged");
if (a != null) {
    print("name: " + a.getName());
}

// Expected output:
// name: Tagged
