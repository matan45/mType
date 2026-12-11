// MYT-611: a literal argument is checked against the parameter's array type
// at any depth, like a declaration.
class Thing { public constructor() {} }

function first(int[][] g): int { return g[0][0]; }

Thing t = new Thing();
print(first([[1, 2], [t]]));
