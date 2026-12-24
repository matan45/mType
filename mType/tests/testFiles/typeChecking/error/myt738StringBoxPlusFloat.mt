// MYT-738: the text was typed as float.
import * from "../../lib/primitives/String.mt";
String text = new String("s");
float x = text + 1.5;
print(x);
