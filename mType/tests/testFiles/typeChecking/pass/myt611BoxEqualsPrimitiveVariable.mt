// MYT-611: `==` and `!=` between a box and a variable of its own primitive
// compare the values: Int and Float against int or float, Bool against bool,
// String against string. They used to be rejected ("cannot apply 'operator'
// to object and int") unless the primitive was a literal.
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/Float.mt";
import * from "../../lib/primitives/Bool.mt";
import * from "../../lib/primitives/String.mt";

Int a = 5;
int i = 5;
int j = 6;
print(a == i);
print(a != i);
print(a == j);
print(j != a);

Float x = 2.5;
float y = 2.5;
print(x == y);
print(x != y);
float five = 5.0;
print(a == five);
print(five != a);

Bool flag = true;
bool t = true;
bool no = false;
print(flag == t);
print(flag != t);
print(no == flag);

String name = "abc";
string s = "abc";
string other = "abd";
print(name == s);
print(name != s);
print(other == name);

int same = 0;
for (int r = 0; r < 3000; r = r + 1) {
    if (a == r % 10) { same = same + 1; }
    if (name != s) { same = same + 1000000; }
}
print(same);

// Expected output:
// true
// false
// false
// true
// true
// false
// true
// false
// true
// false
// false
// true
// false
// false
// 300
