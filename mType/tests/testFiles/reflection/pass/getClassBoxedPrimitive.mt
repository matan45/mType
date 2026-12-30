// MYT-547: getClass() on a raw primitive returns its box class, as a method
// call on the value dispatches to it: int -> Int, float -> Float,
// bool -> Bool, string -> String (the same mirror as Class.forName).
import * from "../../lib/reflect/Class.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/Float.mt";
import * from "../../lib/primitives/Bool.mt";
import * from "../../lib/primitives/String.mt";

int n = 7;
float f = 1.5;
bool b = true;
string s = "text";
print("int: " + n.getClass().getName() + " same=" + (n.getClass() == Class::forName("Int")));
print("float: " + f.getClass().getName() + " same=" + (f.getClass() == Class::forName("Float")));
print("bool: " + b.getClass().getName() + " same=" + (b.getClass() == Class::forName("Bool")));
print("string: " + s.getClass().getName() + " same=" + (s.getClass() == Class::forName("String")));
print("value class: " + n.getClass().isValueClass());

// Expected output:
// int: Int same=true
// float: Float same=true
// bool: Bool same=true
// string: String same=true
// value class: true
