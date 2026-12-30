// MYT-649: only the String box goes into a string; an Int box does not.
import * from "../../lib/primitives/Int.mt";

Int b = 4;
string s = b;
print(s);

// Expected error: Type mismatch: cannot assign object to string
