// MYT-556: Library::getLoaded() lists the main program first, as
// Library::MAIN. Its classes and interfaces are this program's (abstract,
// value, generic and never used ones included) and the stdlib it imports,
// sorted by name; nothing compiler-internal (a lambda, an annotation
// declaration) is listed as a class. getLibrary() of a class is that same
// Library object. Object belongs to the main program; no file declares it.
import * from "../../lib/reflect/Class.mt";
import * from "../../lib/primitives/String.mt";

annotation Marker {
}

interface Drawable {
    function draw(): string;
}

interface IntOp {
    function apply(int x): int;
}

class Zeta {
    public constructor() { }
}

abstract class Shape {
    public constructor() { }
}

value class Point {
    public int x;

    public constructor(int x) {
        this.x = x;
    }
}

class Box<T> {
    public T? item;

    public constructor() {
        this.item = null;
    }
}

class Unused {
    public constructor() { }
}

@Marker
class Alpha implements Drawable {
    public constructor() { }

    public function draw(): string {
        return "alpha";
    }
}

// The names of the types this file declares, in listing order.
function own(Class[] types): string {
    string text = "";
    for (Class type : types) {
        if (type.getSourceFile().endsWith("discoveryAllClasses.mt")) {
            text = text + " " + type.getName();
        }
    }
    return text;
}

function sorted(Class[] types): bool {
    for (int i = 1; i < types.length; i = i + 1) {
        if (compareStrings(types[i - 1].getName(), types[i].getName()) > 0) {
            return false;
        }
    }
    return true;
}

function internal(Class[] types): int {
    int count = 0;
    for (Class type : types) {
        string name = type.getName();
        if (name.startsWith("$") || name.startsWith("__") || name.contains("<")) {
            count = count + 1;
        }
    }
    return count;
}

IntOp twice = x -> x * 2;
print("lambda runs: " + twice.apply(4));

Library[] libraries = Library::getLoaded();
Library main = libraries[0];
print("first: " + main.getName() + " main=" + main.isMainProgram() + " MAIN=" + (main.getName() == Library::MAIN));
Class[] classes = main.getClasses();
print("classes:" + own(classes));
print("interfaces:" + own(main.getInterfaces()));
print("sorted: " + sorted(classes) + " " + sorted(main.getInterfaces()) + ", internal: " + internal(classes));
print("same Library: " + (Class::forName("Alpha").getLibrary() == main) + " " + (Library::getLoaded()[0] == main));
Class object = Class::forName("Object");
print("Object: in main=" + (object.getLibrary() == main) + " file=[" + object.getSourceFile() + "]");
print("Class listed: " + (Class::forName("Class").getLibrary() == main));

// Expected output:
// lambda runs: 8
// first: <main> main=true MAIN=true
// classes: Alpha Box Point Shape Unused Zeta
// interfaces: Drawable IntOp
// sorted: true true, internal: 0
// same Library: true true
// Object: in main=true file=[]
// Class listed: true
