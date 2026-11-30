// MYT-600: arrays have Class mirrors. forName("Num[]") used to fail with
// "array classes are not supported by reflection yet". getComponentType()
// peels one dimension and is null for a non-array Class.

import * from "../../lib/reflect/Class.mt";

class Num {
    public int v;
    public constructor(int v) { this.v = v; }
}

Class nums = Class::forName("Num[]");
print(nums.getName());
print(nums.isArray());
print(nums.getRawName());
print(nums.getSimpleName());

Class grid = Class::forName("Num[][]");
print(grid.getName());
Class? row = grid.getComponentType();
if (row != null) {
    print(row.getName());
    Class? element = row.getComponentType();
    if (element != null) {
        print(element.getName());
        print(element.isArray());
        print(element.getComponentType() == null);
    }
}

Class ints = Class::forName("int[]");
print(ints.getName());
print(ints.isArray());

// Expected output:
// Num[]
// true
// Num[]
// Num[]
// Num[][]
// Num[]
// Num
// false
// true
// int[]
// true
