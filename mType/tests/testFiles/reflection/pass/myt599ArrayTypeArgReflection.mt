// MYT-599: reflection on a generic type whose type argument is an array.
// `new Box<Num[]>(...)` now keeps its `[]`, so getClass() asks Class.forName
// for "Box<Num[]>". The array argument resolves to a reified array type
// instead of a lookup of a class named "Num[]". getName(), isClosed() and
// handle interning work. getTypeArguments() on an array argument is not
// supported yet (see the myt599GetTypeArgumentsArrayArg error fixture).

import * from "../../lib/reflect/Class.mt";
import * from "../../lib/primitives/Box.mt";

class Num {
    public int v;
    public constructor(int v) { this.v = v; }
}

Num[] a = new Num[1];
Box<Num[]> b = new Box<Num[]>(a);
Class c = b.getClass();
print("getName: " + c.getName());
print("getRawName: " + c.getRawName());
print("isClosed: " + c.isClosed());
print("isOpen: " + c.isOpen());

Class byName = Class::forName("Box<Num[]>");
print("Handle matches forName: " + (c.getNativeHandle() == byName.getNativeHandle()));

Class primGrid = Class::forName("Box<int[][]>");
print("Primitive grid getName: " + primGrid.getName());

Class nested = Class::forName("Box<Box<Num[]>>");
Class[] nestedArgs = nested.getTypeArguments();
print("Nested arg getName: " + nestedArgs[0].getName());
print("Nested arg isClosed: " + nestedArgs[0].isClosed());

print("Test passed");

// Expected output:
// getName: Box<Num[]>
// getRawName: Box
// isClosed: true
// isOpen: false
// Handle matches forName: true
// Primitive grid getName: Box<int[][]>
// Nested arg getName: Box<Num[]>
// Nested arg isClosed: true
// Test passed
