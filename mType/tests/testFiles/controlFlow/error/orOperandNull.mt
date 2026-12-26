// A null is no bool.
import * from "../../lib/primitives/Bool.mt";
Bool x = false;
bool b = x || null;
print(b);
