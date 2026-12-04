// MYT-611: an element after the first that does not fit the declared element
// type is an error. `int[] a = [1, t]` used to compile, because the literal
// was typed int[] from its first element.
class Thing { public constructor() {} }

Thing t = new Thing();
int[] a = [1, t];
print("unreachable");
