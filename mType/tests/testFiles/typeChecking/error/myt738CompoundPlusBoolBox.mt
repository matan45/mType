// MYT-738: `+=` is the same operator.
import * from "../../lib/primitives/Bool.mt";
Bool a = new Bool(true);
a += true;
print(a);
