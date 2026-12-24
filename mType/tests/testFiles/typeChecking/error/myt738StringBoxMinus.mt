// MYT-738: a String object has no operator that a string lacks. This compiled
// to a call of a subtract() that String does not have.
import * from "../../lib/primitives/String.mt";
String a = new String("a");
print(a - "b");
