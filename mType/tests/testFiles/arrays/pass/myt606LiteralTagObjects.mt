// MYT-606: an object array literal takes its target's element type (on
// declaration, return and reassignment), nested literals carry the inner
// array type, and an empty literal takes its target type. A row of an
// int[][] literal used to be Object[], so storing `new int[3]` into it threw.
class Animal { public constructor() {} }
class Dog extends Animal { public constructor() {} }
class Cat extends Animal { public constructor() {} }
class Num { public int v; public constructor(int v) { this.v = v; } }

function pets(): Animal[] {
    return [new Dog()];
}

Num[] nums = [new Num(1)];
print(nums isClassOf Num[]);
Animal[] zoo = [new Dog()];
print(zoo isClassOf Animal[]);
print(zoo isClassOf Dog[]);
zoo[0] = new Cat();
print(zoo[0] isClassOf Cat);
Animal[] more = pets();
print(more isClassOf Animal[]);
more = [new Cat(), new Dog()];
print(more isClassOf Animal[]);
int[][] grid = [[1, 2], [3]];
print(grid isClassOf int[][]);
grid[1] = new int[3];
print(grid[1].length);
Num[] none = [];
print(none isClassOf Num[]);
print(none.length);

// Expected output:
// true
// true
// false
// true
// true
// true
// true
// 3
// true
// 0
