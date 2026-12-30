// A null is no bool.
import * from "../../lib/primitives/Bool.mt";
Bool x = true;
bool b = null && x;
print(b);
