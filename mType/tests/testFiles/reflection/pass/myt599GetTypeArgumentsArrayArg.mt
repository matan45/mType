// MYT-599 / MYT-600: asking a closed handle for its type arguments when one
// of them is an array returns an array mirror for it. MYT-599 pinned this as
// an error ("Array type arguments are not supported by reflection yet")
// because reflection had no Class for arrays; MYT-600 added array mirrors.
// It must not report "Class not found: Array".

import * from "../../lib/reflect/Class.mt";
import * from "../../lib/primitives/Box.mt";

class Num {
    public int v;
    public constructor(int v) { this.v = v; }
}

Class c = Class::forName("Box<Num[]>");
Class[] args = c.getTypeArguments();
print(args.length);
print(args[0].getName());
print(args[0].isArray());

// Expected output:
// 1
// Num[]
// true
