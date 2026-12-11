// MYT-611: a returned literal is checked against the function's array return
// type at any depth, like a declaration.
class Thing { public constructor() {} }

function make(): int[][] {
    Thing t = new Thing();
    return [[1], [t]];
}

print(make()[0][0]);
