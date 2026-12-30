// Test: Class::forName(null) must reject — null is not a valid class name.
// MYT-720: null no longer compiles into forName's string parameter, so the
// native behind it is called directly.

import * from "../../lib/reflect/Class.mt";

Class c = __reflect_forNameMirror(null);

print("Should not reach here");
