// MYT-611: every element of an array literal is checked against the declared
// type, at any depth. This used to compile: a literal was typed from its
// first element only, so the row holding an object went unseen and an
// `int[][]` held a row of objects.
class Thing { public constructor() {} }

Thing objectValue = new Thing();
int[][] g = [[1, 2], [objectValue]];
print("unreachable");
