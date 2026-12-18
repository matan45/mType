// MYT-554: getClassValue on a key the annotation does not carry is an
// IllegalArgumentException.
import * from "../../lib/reflect/Class.mt";

annotation Uses {
    Class main;
}

class Engine { }

@Uses(main = Engine)
class App { }

Annotation? uses = Class::forName("App").getAnnotation("Uses");
if (uses != null) {
    Class missing = uses.getClassValue("other");
    print("FAIL: " + missing.getName());
}

// Expected error: parameter not present
