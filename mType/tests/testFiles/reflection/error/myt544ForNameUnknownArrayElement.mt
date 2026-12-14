// Error: MYT-544 — an array of a closed generic whose argument is unknown
// names the innermost unknown type.
import * from "../../lib/reflect/Class.mt";

class Box<T> { }

Class broken = Class::forName("Box<Nope>[]");
print("unreachable");
