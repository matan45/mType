// MYT-611: only a box is unboxed for `==` against its primitive. An object of
// another class compared with an int is still a type error, and the error
// names the operator.
class Thing { public constructor() {} }

Thing t = new Thing();
int i = 1;
print(t == i);
