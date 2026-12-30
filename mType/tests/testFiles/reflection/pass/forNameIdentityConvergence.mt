// Test: two Class.forName calls for the same canonical parameterized type
// converge to the same Class (MYT-543: one canonical mirror per interned type).
// Spaces inside the type argument list don't break identity because both
// paths funnel through the same canonical-string key.

import * from "../../lib/reflect/Class.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/Box.mt";

Class a = Class::forName("Box<Int>");
Class b = Class::forName("Box<Int>");
Class c = Class::forName("Box< Int >");

print("a == b: " + (a == b));
print("a == c: " + (a == c));
print("a getName: " + a.getName());
print("c getName: " + c.getName());

print("Test passed");
