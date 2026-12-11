// MYT-611: a cast to a primitive unwraps a box of that primitive held in an
// Object. `(int) o` used to return the Int box itself: the cast's static type
// is int, so the box's pointer bits were read as the int (an array index far
// out of bounds). A cast to the box class still returns the box.
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/Float.mt";
import * from "../../lib/primitives/Bool.mt";
import * from "../../lib/primitives/String.mt";

Object i = new Int(3);
int x = (int) i;
int[] arr = [10, 20, 30, 40, 50];
print(x + 1);
print(arr[x]);

Object f = new Float(1.5);
float y = (float) f;
print(y * 2.0);

Object b = new Bool(true);
bool z = (bool) b;
if (z) { print("yes"); }

Object s = new String("text");
string w = (string) s;
print(w + "!");

Int boxed = (Int) i;
print(boxed.getValue() + 4);

// Expected output:
// 4
// 40
// 3
// yes
// text!
// 7
