// MYT-738: `1 + text` had no type, so an int took it.
import * from "../../lib/primitives/String.mt";
String text = new String("s");
int x = 1 + text;
print(x);
