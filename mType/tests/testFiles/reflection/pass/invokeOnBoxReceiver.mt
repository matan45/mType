// MYT-550: Int and String receivers (value classes) work with invoke.
import * from "../../lib/reflect/Class.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/String.mt";

Object[] none = new Object[0];
Int n = new Int(41);
print("Int receiver: " + Class::forName("Int").getMethod("getValue", 0).invoke(n, none));
String s = new String("hello");
print("String receiver: " + Class::forName("String").getMethod("length", 0).invoke(s, none));

// Expected output:
// Int receiver: 41
// String receiver: 5
