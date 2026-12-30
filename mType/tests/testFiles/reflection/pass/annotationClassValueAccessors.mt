// MYT-554: getClassValue / getClassValues return the Class(es) a Class or
// Class[] parameter names (an interface too); getClassName / getClassNames
// still return the names. A parameter of another type is an
// IllegalArgumentException.
import * from "../../lib/reflect/Class.mt";

interface Plugin { }

class Engine { }

class Helper { }

annotation Uses {
    Class main;
    Class[] helpers;
}

@Uses(main = Engine, helpers = [Helper, Plugin])
class App { }

Annotation? uses = Class::forName("App").getAnnotation("Uses");
if (uses != null) {
    Class main = uses.getClassValue("main");
    print("main == Engine: " + (main == Class::forName("Engine")));
    Class[] helpers = uses.getClassValues("helpers");
    print("helpers: " + helpers.length + " " + helpers[0].getName() + " " + helpers[1].getName());
    print("interface value: " + helpers[1].isInterface());
    print("names: " + uses.getClassName("main") + " " + uses.getClassNames("helpers")[1]);
    try {
        Class _wrong = uses.getClassValue("helpers");
        print("FAIL: getClassValue returned");
    } catch (IllegalArgumentException e) {
        print("wrong type: " + e.getMessage());
    }
}

// Expected output:
// main == Engine: true
// helpers: 2 Helper Plugin
// interface value: true
// names: Engine Plugin
// wrong type: __reflect_getAnnotationClassValue: parameter is not Class
