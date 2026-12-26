// A null is no bool.
import * from "../../lib/primitives/Bool.mt";
Bool x = true;
bool b = x && null;
print(b);
