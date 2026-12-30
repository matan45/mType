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
    print(uses.getClassValue("main") == Class::forName("Engine"));   // true
    Class[] helpers = uses.getClassValues("helpers");
    print(helpers[1].getName() + " " + helpers[1].isInterface());    // Plugin true
    print(uses.getClassName("main"));                                // Engine: the name as written
}
