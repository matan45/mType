// MYT-42: box.getClass() and Class.forName("Box<Int>") share the same
// interned handle via ReifiedTypeRegistry; MYT-543: they are the same Class
// object.

import * from "../../lib/reflect/Class.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/Box.mt";

Box<Int> b = new Box<Int>(7);
Class viaInstance = b.getClass();
Class viaForName = Class::forName("Box<Int>");

print("same Class: " + (viaInstance == viaForName));
print("names equal: " + (viaInstance.getName() == viaForName.getName()));
print("Test passed");
