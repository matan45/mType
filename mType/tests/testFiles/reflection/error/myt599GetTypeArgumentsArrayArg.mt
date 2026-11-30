// MYT-599: reflection has no Class mirror for array types yet, so asking a
// closed handle for its type arguments fails clearly when one of them is an
// array. It must not report "Class not found: Array".

import * from "../../lib/reflect/Class.mt";
import * from "../../lib/primitives/Box.mt";

class Num {
    public int v;
    public constructor(int v) { this.v = v; }
}

Class c = Class::forName("Box<Num[]>");
Class[] args = c.getTypeArguments();
print("unreachable");
