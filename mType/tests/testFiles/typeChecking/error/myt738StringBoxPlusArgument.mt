// MYT-738: a call took the text for an int.
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";
function twice(int x): int { return x * 2; }
print(twice(new String("s") + new Int(1)));
