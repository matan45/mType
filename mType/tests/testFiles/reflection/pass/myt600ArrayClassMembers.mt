// MYT-600: every class native answers for an array mirror: no members, not
// generic, final and abstract (Java parity), and Object as its superclass.

import * from "../../lib/reflect/Class.mt";

class Num {
    public int v;
    public constructor(int v) { this.v = v; }
}

Class nums = Class::forName("Num[]");
print(nums.getFields().length);
print(nums.getMethods().length);
print(nums.getConstructors().length);
print(nums.getAnnotations().length);
print(nums.getInterfaces().length);
print(nums.getTypeParameters().length);
print(nums.getTypeArguments().length);
print(nums.isInterface());
print(nums.isGeneric());
print(nums.isClosed());
print(nums.isAbstract());
print(nums.isFinal());
print(nums.getModifiers());
print(nums.hasAnnotation("Deprecated"));
Class? parent = nums.getSuperclass();
if (parent != null) {
    print(parent.getName());
}

// Expected output:
// 0
// 0
// 0
// 0
// 0
// 0
// 0
// false
// false
// false
// true
// true
// 48
// false
// Object
