// MYT-606: a literal passed to a constructor's array parameter is built as
// the parameter type, like other arguments. A literal row that cannot be
// built as the row type (here it holds an Object) stays Object[], so the
// outer array stays Object[] too and a row can still be replaced, as before
// MYT-606. (The untyped value here used to be a type-inferred local; since
// MYT-609 that local has its initializer's type, int, and builds as int[].)
class Animal { public constructor() {} }
class Dog extends Animal { public constructor() {} }

class Holder {
    public Animal[] pets;
    public constructor(Animal[] pets) { this.pets = pets; }
}

function replaceRow(Object x): int {
    int[][] g = [[1, 2], [x]];
    g[1] = [3, 4];
    return g[1][0];
}

Holder h = new Holder([new Dog()]);
print(h.pets isClassOf Animal[]);
print(replaceRow(new Dog()));

// Expected output:
// true
// 3
