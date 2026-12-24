// MYT-738: `+=` stored a text in a float.
import * from "../../lib/primitives/String.mt";
float sum = 1.5;
sum += new String("s");
print(sum);
