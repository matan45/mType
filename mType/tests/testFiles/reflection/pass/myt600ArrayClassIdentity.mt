// MYT-600: an array mirror is interned: forName("Num[]") twice, and the
// `Num[]` argument of Box<Num[]>, are the same Class. An array of a closed
// generic keeps its arguments in getName() and drops them in getRawName().

import * from "../../lib/reflect/Class.mt";
import * from "../../lib/primitives/Box.mt";

class Num {
    public int v;
    public constructor(int v) { this.v = v; }
}

Class first = Class::forName("Num[]");
Class second = Class::forName("Num[]");
print(first.equals(second));
print(first.getNativeHandle() == second.getNativeHandle());

Class boxed = Class::forName("Box<Num[]>");
Class[] args = boxed.getTypeArguments();
print(args.length);
print(args[0].getName());
print(args[0].getNativeHandle() == first.getNativeHandle());

Class boxes = Class::forName("Box<Num>[]");
print(boxes.getName());
print(boxes.getRawName());
Class? element = boxes.getComponentType();
if (element != null) {
    print(element.getName());
    print(element.isClosed());
}

// Expected output:
// true
// true
// 1
// Num[]
// true
// Box<Num>[]
// Box[]
// Box<Num>
// true
