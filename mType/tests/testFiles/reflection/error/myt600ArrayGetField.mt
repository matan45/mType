// MYT-600: an array mirror has no fields; getField fails like it does for a
// class without the field.

import * from "../../lib/reflect/Class.mt";

class Num {
    public int v;
    public constructor(int v) { this.v = v; }
}

Class nums = Class::forName("Num[]");
nums.getField("length");
print("unreachable");
