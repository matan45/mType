// MYT-554: getClassValue on a parameter that is not a Class is an
// IllegalArgumentException.
import * from "../../lib/reflect/Class.mt";

annotation Named {
    string label;
}

@Named(label = "x")
class Thing { }

Annotation? named = Class::forName("Thing").getAnnotation("Named");
if (named != null) {
    Class wrong = named.getClassValue("label");
    print("FAIL: " + wrong.getName());
}

// Expected error: parameter is not Class
