// MYT-600: the element of an array name must resolve like any other type name.

import * from "../../lib/reflect/Class.mt";

Class missing = Class::forName("Nope[]");
print("unreachable");
