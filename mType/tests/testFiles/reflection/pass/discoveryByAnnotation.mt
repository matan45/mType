// MYT-556: classes by annotation, per library (getClassesWithAnnotation) and
// program-wide (Library::findClassesWithAnnotation), sorted by name. As
// Class.hasAnnotation: a superclass's annotation counts when it is
// @Inherited, not otherwise. An unknown annotation and a SOURCE-retained one
// (stripped before run time) find nothing. The result equals filtering
// getClasses() with hasAnnotation.
import * from "../../lib/reflect/Class.mt";
import * from "../../lib/primitives/String.mt";

@Inherited
annotation Plugin {
    string name = "";
}

annotation Local {
}

@Retention(SOURCE)
annotation Draft {
}

@Plugin(name = "base")
class BasePlugin {
    public constructor() { }
}

class DerivedPlugin extends BasePlugin {
    public constructor() : super() { }
}

@Plugin(name = "zip")
class Zipper {
    public constructor() { }
}

@Local
class LocalBase {
    public constructor() { }
}

class LocalChild extends LocalBase {
    public constructor() : super() { }
}

@Draft
class Drafted {
    public constructor() { }
}

function names(Class[] types): string {
    string text = "";
    for (Class type : types) {
        text = text + " " + type.getName();
    }
    return "[" + text + " ]";
}

function filtered(Library library, string annotationName): string {
    string text = "";
    for (Class type : library.getClasses()) {
        if (type.hasAnnotation(annotationName)) {
            text = text + " " + type.getName();
        }
    }
    return "[" + text + " ]";
}

Library main = Library::getLoaded()[0];
print("Plugin: " + names(main.getClassesWithAnnotation("Plugin")));
print("Plugin program-wide: " + names(Library::findClassesWithAnnotation("Plugin")));
print("Local: " + names(Library::findClassesWithAnnotation("Local")));
print("unknown: " + names(Library::findClassesWithAnnotation("Nope")));
print("SOURCE: " + names(Library::findClassesWithAnnotation("Draft")));
print("as hasAnnotation: " + (filtered(main, "Plugin") == names(main.getClassesWithAnnotation("Plugin"))) +
      " " + (filtered(main, "Local") == names(main.getClassesWithAnnotation("Local"))));

// Expected output:
// Plugin: [ BasePlugin DerivedPlugin Zipper ]
// Plugin program-wide: [ BasePlugin DerivedPlugin Zipper ]
// Local: [ LocalBase ]
// unknown: [ ]
// SOURCE: [ ]
// as hasAnnotation: true true
