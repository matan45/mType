// MYT-606: a literal passed to a constructor's array parameter is built as
// the parameter type, like other arguments. A literal row that cannot be
// built as the row type (here it holds a type-inferred local) stays Object[],
// so the outer array stays Object[] too and a row can still be replaced, as
// before MYT-606.
class Animal { public constructor() {} }
class Dog extends Animal { public constructor() {} }

class Holder {
    public Animal[] pets;
    public constructor(Animal[] pets) { this.pets = pets; }
}

function replaceRow(): int {
    x = 2;
    int[][] g = [[1, 2], [x]];
    g[1] = [3, 4];
    return g[1][0];
}

Holder h = new Holder([new Dog()]);
print(h.pets isClassOf Animal[]);
print(replaceRow());

// Expected output:
// true
// 3
