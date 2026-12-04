// MYT-606: a literal passed to a constructor's array parameter is built as
// the parameter type, like other arguments.
// (MYT-611: this fixture also declared `int[][] g = [[1, 2], [x]]` with an
// Object `x` and replaced that row. That declaration is now a compile error,
// covered by myt611ArrayLiteralNestedRowMismatch.)
class Animal { public constructor() {} }
class Dog extends Animal { public constructor() {} }

class Holder {
    public Animal[] pets;
    public constructor(Animal[] pets) { this.pets = pets; }
}

Holder h = new Holder([new Dog()]);
print(h.pets isClassOf Animal[]);

// Expected output:
// true
