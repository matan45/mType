// MYT-544: getBoxedType() relates a primitive to its value class and
// getUnboxedType() back; they stay distinct types (isAssignableFrom has no
// boxing). void and lambda have no box; other classes have no primitive.
import * from "../../lib/reflect/Class.mt";
import * from "../../lib/primitives/Int.mt";
import * from "../../lib/primitives/Float.mt";
import * from "../../lib/primitives/Bool.mt";
import * from "../../lib/primitives/String.mt";

class Plain { }

Class intType = Class::forName("int");
Class? boxed = intType.getBoxedType();
if (boxed != null) {
    print("int boxes to " + boxed.getName() + ", same as forName: " + (boxed == Class::forName("Int")));
    Class? back = boxed.getUnboxedType();
    if (back != null) {
        print("Int unboxes to " + back.getName() + ", same mirror: " + (back == intType));
    }
}
string[] names = ["float", "bool", "string"];
for (int i = 0; i < names.length; i = i + 1) {
    Class? box = Class::forName(names[i]).getBoxedType();
    if (box != null) {
        print(names[i] + " -> " + box.getName());
    }
}
print("void box is null: " + (Class::forName("void").getBoxedType() == null));
print("Plain unbox is null: " + (Class::forName("Plain").getUnboxedType() == null));
print("int primitive unbox is null: " + (intType.getUnboxedType() == null));
print("Int from int: " + Class::forName("Int").isAssignableFrom(intType));
print("int from Int: " + intType.isAssignableFrom(Class::forName("Int")));

// Expected output:
// int boxes to Int, same as forName: true
// Int unboxes to int, same mirror: true
// float -> Float
// bool -> Bool
// string -> String
// void box is null: true
// Plain unbox is null: true
// int primitive unbox is null: true
// Int from int: false
// int from Int: false
