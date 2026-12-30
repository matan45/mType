// MYT-557: the Array API on a value that is not an array throws
// IllegalArgumentException naming its type (uncaught here).
import * from "../../lib/reflect/Array.mt";

class Tag {
    public constructor() { }
}

Array::getLength(new Tag());
print("unreachable");
