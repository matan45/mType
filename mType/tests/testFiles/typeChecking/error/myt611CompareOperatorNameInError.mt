// MYT-611: the error for a comparison names the operator. It used to read
// "cannot apply 'operator' to object and int". An object that is not a box
// still cannot be ordered against an int.
class Thing { public constructor() {} }

Thing t = new Thing();
int i = 1;
print(t < i);
