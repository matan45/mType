// MYT-738: a Bool object has no sum; the text was typed as float.
import * from "../../lib/primitives/Bool.mt";
Bool flag = new Bool(true);
float x = flag + 1.5;
print(x);
