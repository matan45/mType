// MYT-556: Class.getLibrary() and getSourceFile(). A class, an interface
// and a closed generic (its class's) belong to the main program, declared in
// this file; ArrayList in lib/collections/ArrayList.mt. An array, a
// primitive and a type parameter have no library and no source file ("").
// The same from a .mtc: the debug locations of a class's code name its file.
import * from "../../lib/reflect/Class.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";
import * from "../../lib/collections/ArrayList.mt";

annotation Kind {
}

// An interface has no code: from a .mtc its file comes from an annotation.
@Kind
interface Shape {
    function area(): int;
}

class Square implements Shape {
    public constructor() { }

    public function area(): int {
        return 4;
    }
}

class Box<T> {
    public T? item;

    public constructor() {
        this.item = null;
    }
}

// The part of a path after its last '/'.
function baseName(string path): string {
    string rest = path;
    int slash = rest.indexOf("/");
    while (slash >= 0) {
        rest = rest.substring(slash + 1, rest.length() - slash - 1).getValue();
        slash = rest.indexOf("/");
    }
    return rest;
}

function describe(string label, Class type): void {
    Library? library = type.getLibrary();
    string name = "null";
    if (library != null) {
        name = library.getName();
    }
    print(label + ": library=" + name + " file=[" + baseName(type.getSourceFile()) + "]");
}

describe("class", Class::forName("Square"));
describe("interface", Class::forName("Shape"));
describe("closed generic", Class::forName("Box<Int>"));
describe("stdlib", Class::forName("ArrayList"));
print("stdlib path: " + Class::forName("ArrayList").getSourceFile().endsWith("collections/ArrayList.mt"));
describe("array", Class::forName("Square[]"));
describe("primitive", Class::forName("int"));
describe("type parameter", Class::forName("Box").getTypeParameters()[0]);
print("no backslash: " + !Class::forName("Square").getSourceFile().contains("\\"));

// Expected output:
// class: library=<main> file=[discoveryClassLibrary.mt]
// interface: library=<main> file=[discoveryClassLibrary.mt]
// closed generic: library=<main> file=[discoveryClassLibrary.mt]
// stdlib: library=<main> file=[ArrayList.mt]
// stdlib path: true
// array: library=null file=[]
// primitive: library=null file=[]
// type parameter: library=null file=[]
// no backslash: true
