// MYT-609: mType never combines an int and a float at run time; the compiler
// widens a typed int (INT_TO_FLOAT). An untyped `+` (here on raw values
// from reflection, whose static type is lost: Held.mt) that meets an int and a
// float is an error in both tiers. It used to promote the int and print 3.5.
// (A program itself cannot put 1 or 2.5 into an Object: MYT-611, MYT-734.)
import * from "../../lib/reflect/Array.mt";
import * from "../support/Held.mt";

function sum(Object a, Object b): Object {
    return keep<Object>(a).as(new Same<Object>()).get() + keep<Object>(b).as(new Same<Object>()).get();
}

int[] ints = [1];
float[] floats = [2.5];
print(sum(Array::get(ints, 0), Array::get(floats, 0)));
