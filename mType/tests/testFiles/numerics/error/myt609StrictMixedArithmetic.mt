// MYT-609: mType never combines an int and a float at run time; the compiler
// widens a typed int (INT_TO_FLOAT). An untyped `+` (here on Object
// parameters) that meets an int and a float is an error in both tiers. It
// used to promote the int and print 3.5.
interface Op {
    function apply(Object a, Object b): Object;
}

Op plus = (a, b) -> a + b;
print(plus.apply(1, 2.5));
