// MYT-609: mType never combines an int and a float at run time; the compiler
// widens a typed int (INT_TO_FLOAT). An untyped `+` (here on Object values
// read from an Object[], which holds any element) that meets an int and a
// float is an error in both tiers. It used to promote the int and print 3.5.
// (MYT-611: this fixture used to pass the raw 1 and 2.5 to Object parameters
// through an interface call; that call is now a compile error, see
// interface/error/myt611InterfaceObjectParamGetsInt.)
function sum(Object[] values): Object {
    Object total = values[0];
    total = total + values[1];
    return total;
}

Object[] values = new Object[2];
values[0] = 1;
values[1] = 2.5;
print(sum(values));
