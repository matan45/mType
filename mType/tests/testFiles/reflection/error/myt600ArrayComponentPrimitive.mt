// MYT-600: the component of `int[]` is the primitive `int`, which has no
// Class mirror yet (MYT-544), so getComponentType() fails clearly.

import * from "../../lib/reflect/Class.mt";

Class ints = Class::forName("int[]");
Class? element = ints.getComponentType();
print("unreachable");
