// MYT-738: a function returned the text as its int.
import * from "../../lib/primitives/String.mt";
function count(String text): int { return text + 1; }
print(count(new String("s")));
