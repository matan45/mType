// MYT-609: mType never combines an int and a float at run time; the compiler
// widens a typed int (INT_TO_FLOAT). An untyped `+` (here on Object values
// read from an Object[], filled by reflection with raw values) that meets an int and a
// float is an error in both tiers. It used to promote the int and print 3.5.
// (A program itself cannot put 1 or 2.5 into an Object: MYT-611, MYT-734.)
import * from "../../lib/reflect/Array.mt";
function sum(Object[] values): Object {
    Object total = values[0];
    total = total + values[1];
    return total;
}

Object[] values = new Object[2];
int[] ints = [1];
float[] floats = [2.5];
values[0] = Array::get(ints, 0);
values[1] = Array::get(floats, 0);
print(sum(values));
