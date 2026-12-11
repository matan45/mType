// MYT-600: an array mirror has no constructors.

import * from "../../lib/reflect/Class.mt";

class Num {
    public int v;
    public constructor(int v) { this.v = v; }
}

Class nums = Class::forName("Num[]");
nums.getConstructor(0);
print("unreachable");
